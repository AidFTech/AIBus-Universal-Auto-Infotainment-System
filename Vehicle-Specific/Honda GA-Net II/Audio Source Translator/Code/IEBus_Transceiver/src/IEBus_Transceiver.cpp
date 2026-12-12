#include "IEBus_Transceiver.h"

IEBusTransceiver transceiver;

//Global setup.
void setup() {
	delay(100);
	
	pinMode(IEBUS_ACTIVE, OUTPUT);
	pinMode(IEBUS_TX_BIT, OUTPUT);
	pinMode(TX_ENABLE, OUTPUT);
	pinMode(RX_ENABLE, OUTPUT);
	pinMode(IEBUS_RX, INPUT);
	pinMode(IEBUS_TX, INPUT);

	pinMode(IEBUS_CLK, INPUT);
	pinMode(IEBUS_START, OUTPUT);

	digitalWrite(IEBUS_ACTIVE, LOW);
	digitalWrite(IEBUS_TX_BIT, LOW);
	digitalWrite(TX_ENABLE, LOW);
	digitalWrite(RX_ENABLE, LOW);
	digitalWrite(IEBUS_START, LOW);

	transceiver.setup();
}

//Global loop.
void loop() {
	transceiver.loop();
}

IEBusTransceiver::IEBusTransceiver() {
	ie_cache_vec.setStorage(ie_cache);
}

//Object setup.
void IEBusTransceiver::setup() {
	ie_serial.begin(57600);
}

//Object loop.
void IEBusTransceiver::loop() {
	read_start:
	const bool ie_active = digitalReadFast(IEBUS_RX) == HIGH && !ie_cache_vec.full();

	if(test_mode)
		goto read_send;

	if(ie_active) { //A message is on its way.
		IE_Message rec;
		if(readMessage(&rec)) {
			ie_cache_vec.push_back(rec);
			last_ie = 0;
		} else {
			//digitalWriteFast(IEBUS_ACTIVE, HIGH);

			elapsedMicros wait;
			while(wait < 100) {
				//ai_driver.cachePending(0x11);
				if(digitalReadFast(IEBUS_RX) == HIGH || digitalReadFast(IEBUS_CLK) == HIGH)
					wait = 0;
			}

			digitalWriteFast(IEBUS_ACTIVE, LOW);
		}
	}

	ai_driver.cachePending(0x11);
	if(ai_driver.getCacheFull())
		digitalWrite(IEBUS_ACTIVE, HIGH);

	if(ie_cache_vec.size() > 0 && (last_ie > IE_TIMER || ie_cache_vec.full())) {
		while(ie_cache_vec.size() > 0) {
			IE_Message* rec = &ie_cache_vec[0];
			AIData rx_msg(rec->l + 6, 0x11, 0x10);
			rx_msg[0] = 0x60;
			rx_msg[1] = rec->sender >> 8;
			rx_msg[2] = rec->sender&0xFF;
			rx_msg[3] = rec->receiver >> 8;
			rx_msg[4] = rec->receiver&0xFF;
			rx_msg[5] = rec->control;

			if(rec->direct)
				rx_msg[1] |= 0x80;

			for(int i=0;i<rec->l;i+=1)
				rx_msg[i+6] = rec->data[i];
			
			ie_cache_vec.remove(0);
			ai_driver.writeAIData(&rx_msg);

			if(digitalReadFast(IEBUS_RX) == HIGH && !ie_cache_vec.full()) {
				//ai_driver.cachePending(0x11);
				last_ie = IE_TIMER-100;
				goto read_start;
			}
		}
	}

	read_send:
	digitalWriteFast(RX_ENABLE, LOW);
	digitalWriteFast(IEBUS_ACTIVE, LOW);

	ai_driver.cachePending(0x11);

	if(ai_driver.getCacheFull())
		digitalWrite(IEBUS_ACTIVE, HIGH);

	elapsedMillis ai_timer;
	while(ai_timer < 50) {
		AIData rx;
		if(ai_driver.dataAvailable() > 0 && ai_driver.readAIData(&rx)) {
			if(rx.sender == 0x10 && rx.receiver == 0x11) { //IEBus message to send.
				#ifdef LOOPBACK
				{ 
					AIData copy(rx.l, 0x11, 0x10, rx.data);
					ai_driver.writeAIData(&copy, false);
				}
				#endif

				if(rx.l > 6 && rx[0] == 0x60) {
					const unsigned long last_ie_timer = last_ie, last_ai_timer = ai_timer;
					
					const uint16_t ie_sender = (uint16_t(rx[1]&0xF)<<8) | rx[2], ie_receiver = (uint16_t(rx[3]&0xF)<<8) | rx[4];
					const uint8_t ctl = rx[5]&0xF;
					const bool direct = (rx[1]&0x80) != 0, no_checksum = (rx[1]&0x40) != 0;

					IE_Message tx(rx.l - 6, ie_sender, ie_receiver, ctl, direct);
					for(int i=0;i<tx.l;i+=1)
						tx.data[i] = rx[i+6];

					if(no_checksum)
						writeMessage(&tx);
					else
						writeMessageChecksum(&tx);
					
					last_ie = last_ie_timer;
					ai_timer = last_ai_timer;
					digitalWrite(IEBUS_ACTIVE, LOW);
				} else if(rx.l >= 3 && rx[0] == 0x65) {
					const int16_t id = (rx[1] << 8) | rx[2];
					this->id = id;
				} else if(rx.l > 1) {
					digitalWrite(IEBUS_TX_BIT, LOW);
					digitalWrite(IEBUS_START, LOW);
					
					const bool rx_test = (rx[1]&0x20) != 0, tx_test = (rx[1]&0x10) != 0;
					if(!rx_test && !tx_test) {
						test_mode = false;
						digitalWrite(TX_ENABLE, LOW);
						digitalWrite(RX_ENABLE, LOW);
					} else if(tx_test) {
						test_mode = true;
						digitalWrite(TX_ENABLE, HIGH);
						digitalWrite(RX_ENABLE, LOW);
						digitalWrite(IEBUS_TX_BIT, rx_test ? HIGH : LOW);
					} else if(rx_test) {
						test_mode = true;
						digitalWrite(TX_ENABLE, LOW);
						digitalWrite(RX_ENABLE, HIGH);
					}
				}
			}

			digitalWriteFast(IEBUS_ACTIVE, LOW);
		}

		if(digitalReadFast(IEBUS_RX) == HIGH)
			goto read_start;
	}

	digitalWriteFast(RX_ENABLE, LOW);
	digitalWriteFast(IEBUS_ACTIVE, LOW);
}

//Read an IEBus message. Return whether successful.
bool IEBusTransceiver::readMessage(IE_Message *rec) {
	noInterrupts();
	digitalWriteFast(IEBUS_ACTIVE, HIGH);
	digitalWriteFast(RX_ENABLE, HIGH);

	bool ack = false, send_ack = false;
	bool success = false;

	int l = 0;
	int16_t msg_data[40];

	int tries = 0;

	//Wait for the start bit to finish.
	TIMER = 0;
	while(digitalReadFast(IEBUS_RX) == HIGH && TIMER < TIMER_START_LIMIT);
	if(TIMER >= TIMER_START_LIMIT || TIMER < TIMER_LIMIT)
		goto read_exit;
	
	{
		const int16_t direct = readBits(1, false, false, false);
		if(direct < 0)
			goto read_exit;
		rec->direct = direct == 1;
	}

	{
		const int16_t sender = readBits(12, true, false, false);
		if(sender < 0)
			goto read_exit;
		rec->sender = sender;
	}

	{
		const int16_t receiver = readBits(12, true, false, false);
		if(receiver < 0)
			goto read_exit;
		rec->receiver = receiver;

		if(receiver == id) {
			TIMER = 0;
			while(digitalReadFast(IEBUS_CLK) == LOW && TIMER < TIMER_LIMIT);
			if(TIMER >= TIMER_LIMIT)
				goto read_exit;

			TIMER = 0;
			digitalWriteFast(IEBUS_START, HIGH);
			while(TIMER < IE_BIT_A_HOLD_ON_LENGTH);
			digitalWriteFast(IEBUS_START, LOW);

			TIMER = 0;
			while((digitalReadFast(IEBUS_RX) == HIGH) && TIMER < IE_NORMAL_BIT_A_LENGTH);

			ack = true;
		} else {
			readBit();
		}
	}

	{
		const int16_t ctl = readBits(4, true, true, ack);
		if(ctl < 0)
			goto read_exit;
		rec->control = ctl;
	}

	{
		const int16_t len = readBits(8, true, true, ack);
		if(len < 0)
			goto read_exit;
		rec->refreshIEData(len);
		l = len;
	}

	for(int i=0;i<l;i+=1) {
		const int16_t data = readBits(8, true, true, ack);

		if(data < 0) {
			if(tries < 25) {
				i -= 1;
				tries += 1;
			} else {
				goto read_exit;
			}
		} else if(i >= 0 && i<sizeof(msg_data)/sizeof(int16_t))
			msg_data[i] = data;
	}

	for(int i=0;i<l;i+=1) {
		if(msg_data[i] < 0)
			goto read_exit;
	}

	rec->refreshIEData(l);
	for(int i=0;i<l;i+=1)
		rec->data[i] = msg_data[i]&0xFF;

	if(rec->checkVaildity())
		success = true;

	//Send Honda acknowledgment.
	if(rec->receiver == id && success && rec->l > 0 && rec->data[0] != 0x80)
		send_ack = true;

	read_exit:
	interrupts();

	elapsedMicros wait;
	while(wait < 100) {
		if(digitalReadFast(IEBUS_RX) == HIGH || digitalReadFast(IEBUS_CLK) == HIGH)
			wait = 0;
	}

	digitalWriteFast(RX_ENABLE, LOW);
	digitalWriteFast(IEBUS_ACTIVE, LOW);

	if(send_ack && success) {
		elapsedMicros wait;
		while(wait < 100);

		uint8_t ack_data[] = {0x80};
		IE_Message msg_ack(sizeof(ack_data), rec->receiver, rec->sender, 0xF, true);
		msg_ack.refreshIEData(ack_data);
		writeMessageChecksum(&msg_ack);
	} else if(!success) {
		
	}

	interrupts();
	digitalWriteFast(RX_ENABLE, LOW);
	digitalWriteFast(IEBUS_ACTIVE, LOW);

	return success;
}

//Read a bit from IEBus.
inline int8_t readBit() {
	TIMER = 0;
	while(digitalReadFast(IEBUS_CLK) == LOW);
	if(TIMER >= TIMER_LIMIT)
		return -1;

	TIMER = 0;
	while(digitalReadFast(IEBUS_CLK) == HIGH);
	if(TIMER >= TIMER_LIMIT)
		return -1;

	if(digitalReadFast(IEBUS_RX) == LOW) //Pulse shorter than clock. 1.
		return 1;
	else
		return 0;
}

//Read a set of bits from IEBus. Returns the number read if successful. 
inline int16_t readBits(int count, const bool use_parity, const bool use_ack, bool ack) {
	if(count < 0)
		count = 0;
	if(count > 15)
		count = 15;

	int16_t num = 0;
	bool parity = false, success = true, failed_ack = false;

	int8_t bit;

	for(int i=0;i<count;i+=1) {
		num <<= 1;
		
		bit = readBit();

		if(bit < 0)
			success = false;

		if(success && bit > 0) {
			num |= 0b1;
			parity = !parity;
		}
	}

	if(use_parity) {
		bit = readBit();
		if(bit < 0) {
			success = false;
			failed_ack = true;
		}

		if((bit > 0) != parity) {
			if(ack)
				failed_ack = true;
			ack = false;
			if(!use_ack)
				success = false;
		}
	}

	if(success && use_ack && ack) {
		TIMER = 0;
		while(digitalReadFast(IEBUS_CLK) == LOW && TIMER < TIMER_LIMIT);
		if(TIMER >= TIMER_LIMIT) {
			success = false;
			goto read_exit;
		}

		TIMER = 0;
		digitalWriteFast(IEBUS_START, HIGH);
		while(TIMER < IE_BIT_A_HOLD_ON_LENGTH);
		digitalWriteFast(IEBUS_START, LOW);

		TIMER = 0;
		while((digitalReadFast(IEBUS_CLK) == HIGH) && TIMER < TIMER_LIMIT);
		if(TIMER >= TIMER_LIMIT)
			success = false;
	} else if(use_ack) {
		readBit();
		if(failed_ack) //Parity failed.
			success = false;
	}

	read_exit:

	if(success)
		return num;
	else return -1;
}

//Write a bit to IEBus.
inline void writeBit(const bool bit) {
	digitalWriteFast(IEBUS_TX_BIT, bit ? HIGH : LOW);
	TIMER = 0;
	while(digitalReadFast(IEBUS_CLK) == LOW && TIMER < TIMER_LIMIT);
}

//Write a set of bits to IEBus.
inline void writeBits(const int count, const uint16_t data, const bool use_parity, const bool use_ack) {
	bool parity = false;
	
	for(int i=count-1;i>=0;i-=1) {
		TIMER = 0;
		while((digitalReadFast(IEBUS_TX) == HIGH || digitalReadFast(IEBUS_CLK) == HIGH) && TIMER < TIMER_LIMIT);
		
		if(TIMER >= TIMER_LIMIT)
			return;

		const bool b = (data&(1<<i)) != 0;
		writeBit(b);
		if(b)
			parity = !parity;
	}

	if(use_parity) {
		TIMER = 0;
		while((digitalReadFast(IEBUS_TX) == HIGH || digitalReadFast(IEBUS_CLK) == HIGH) && TIMER < TIMER_LIMIT );
		writeBit(parity);
	}

	if(use_ack) {
		TIMER = 0;
		while((digitalReadFast(IEBUS_TX) == HIGH || digitalReadFast(IEBUS_CLK) == HIGH || digitalReadFast(IEBUS_RX) == HIGH) && TIMER < TIMER_LIMIT);
		writeBit(true);
	}
}

//Write a full message to IEBus.
void IEBusTransceiver::writeMessage(IE_Message* ie_data, const bool ack) {
	//digitalWriteFast(IEBUS_ACTIVE, HIGH);

	if(ie_data->l > 0 && ie_data->data[0] != 0x80) {
		unsigned long wait = digitalRead(IEBUS_RX) == HIGH ? 200 : 100;
		elapsedMicros ie_delay;
		bool reset = false;
		while(ie_delay < wait) {
			if(digitalReadFast(IEBUS_RX) == HIGH) {
				ie_delay = 0;
				if(!reset) {
					wait = 200;
					reset = true;
				}
			}
		}
	}

	noInterrupts();
	digitalWriteFast(TX_ENABLE, HIGH);

	bool success = false;

	TIMER = 0;
	digitalWriteFast(IEBUS_START, HIGH);
	digitalWriteFast(IEBUS_TX_BIT, HIGH);
	while(TIMER < IE_START_HOLD_ON_LENGTH || digitalReadFast(IEBUS_CLK) == HIGH);
	digitalWriteFast(IEBUS_START, LOW);

	writeBits(1, ie_data->direct ? 1 : 0, false, false);
	writeBits(12, ie_data->sender, true, false);
	writeBits(12, ie_data->receiver, true, true);
	writeBits(4, ie_data->control, true, true);
	writeBits(8, ie_data->l&0xFF, true, true);
	for(int i=0;i<ie_data->l;i += 1)
		writeBits(8, ie_data->data[i], true, true);

	TIMER = 0;
	//while((digitalReadFast(IEBUS_TX) == HIGH || digitalReadFast(IEBUS_CLK) == HIGH) && TIMER < TIMER_LIMIT);

	//if(TIMER >= TIMER_LIMIT)
	//	goto write_end;

	success = true;

	write_end:
	interrupts();
	digitalWriteFast(IEBUS_ACTIVE, LOW);
	digitalWriteFast(TX_ENABLE, LOW);

	if(success && ack && ie_data->direct && ie_data->sender == id && ie_data->l > 0 && ie_data->data[0] != 0x80) {
		int tries = 0;
		elapsedMillis send_timer;
		bool ack_rec = false;

		while(tries < 25) {
			const bool ie_active = digitalRead(IEBUS_RX) == HIGH;
			if(ie_active) {
				IE_Message rec;
				const unsigned long last_timer = send_timer;
				if(readMessage(&rec)) {
					if(rec.sender == ie_data->receiver && rec.receiver == ie_data->sender && rec.l > 0 && rec.data[0] == 0x80) {
						ack_rec = true;
						break;
					} else if((rec.receiver == ie_data->sender || rec.receiver == id) && rec.l > 0 && rec.data[0] != 0x80) {
						ie_cache_vec.push_back(rec);
						last_ie = 0;
					}
				} else {
					//digitalWriteFast(IEBUS_ACTIVE, HIGH);

					elapsedMicros wait;
					while(wait < 100) {
						//ai_driver.cachePending(0x11);
						if(digitalReadFast(IEBUS_RX) == HIGH || digitalReadFast(IEBUS_CLK) == HIGH)
							wait = 0;
					}

					digitalWriteFast(IEBUS_ACTIVE, LOW);
				}
				send_timer = last_timer;
			}

			if(!ack_rec && send_timer > 300) {
				send_timer = 0;
				tries += 1;
				writeMessage(ie_data, false);
			}
		}
	}
}

//Write a message to IEBus with a Honda checksum.
void IEBusTransceiver::writeMessageChecksum(IE_Message* ie_data) {
	const uint8_t checksum = ie_data->getChecksum();

	IE_Message new_msg(ie_data->l+1, ie_data->sender, ie_data->receiver, ie_data->control, ie_data->direct);
	
	for(int i=0;i<ie_data->l;i+=1)
		new_msg.data[i] = ie_data->data[i];

	new_msg.data[new_msg.l-1] = checksum;
	writeMessage(&new_msg);
}