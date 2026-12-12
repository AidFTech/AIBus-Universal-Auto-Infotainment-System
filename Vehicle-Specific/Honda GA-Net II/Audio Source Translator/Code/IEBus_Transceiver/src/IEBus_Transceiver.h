#include <Arduino.h>
#include <stdint.h>
#include <SoftwareSerial.h>

#include <elapsedMillis.h>
#include <Vector.h>

#include "AIBus.h"
#include "AIBus_Handler.h"
#include "IEBus.h"

#ifndef IEBUSTRANSCEIVER_H
#define IEBUSTRANSCEIVER_H

#define IEBUS_ACTIVE PIN_PA2 //High when an AIBus operation is active and serial listening is off.
#define IEBUS_TX_BIT PIN_PA3 //High when a 1 is to be sent.
#define TX_ENABLE PIN_PA4 //High to enable the TX clock.
#define RX_ENABLE PIN_PA5 //High to enable the RX clock.
#define IEBUS_RX PIN_PA6 //Receiving input.
#define IEBUS_TX PIN_PA7 //Sending input.

#define IEBUS_CLK PIN_PC1 //Clock input.
#define IEBUS_START PIN_PC2 //Start bit output.

#define IE_TIMER 300

#define IE_BIT_0_HOLD_ON_LENGTH int(30e-6*F_CPU)
#define IE_BIT_A_HOLD_ON_LENGTH int(27e-6*F_CPU)

#define IE_BIT_COMPARE_LENGTH int(25e-6*F_CPU)
#define IE_NORMAL_BIT_A_LENGTH int(32e-6*F_CPU)
#define IE_NORMAL_BIT_LENGTH int(32e-6*F_CPU)
#define IE_TEST_BIT_LENGTH int(38e-6*F_CPU)

#define IE_START_HOLD_ON_LENGTH int(145e-6*F_CPU)
#define IE_ACK_REPEAT_LIMIT int(200e-3*F_CPU)

#define IE_CACHE_SIZE 8
#define AI_CACHE_SIZE 8

#define TIMER TCB2.CNT
#define TIMER_LIMIT int(40e-6*F_CPU)
#define TIMER_START_LIMIT int(350e-6*F_CPU)

class IEBusTransceiver {
public:
	IEBusTransceiver();

	void setup();
	void loop();

private:
	inline bool readMessage(IE_Message* rec);

	inline void writeMessage(IE_Message* ie_data, const bool ack = true);
	inline void writeMessageChecksum(IE_Message* ie_data);

	SoftwareSerial ie_serial = SoftwareSerial(PIN_PA0, PIN_PA1);

	AIBusHandler ai_driver = AIBusHandler(&ie_serial, PIN_PA0, 0x11);

	IE_Message ie_cache[IE_CACHE_SIZE];
	Vector<IE_Message> ie_cache_vec;

	elapsedMillis last_ie;
	int avail = 0;

	int16_t id = 0x100;

	bool test_mode = false;
};

void setup();
void loop();

inline int8_t readBit();
inline int16_t readBits(int count, bool use_parity, const bool use_ack, bool ack);
inline void writeBit(const bool bit);
inline void writeBits(const int count, const uint16_t data, const bool use_parity, const bool use_ack);

#endif