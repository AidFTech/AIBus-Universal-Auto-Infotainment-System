#include <Arduino.h>
#include <stdint.h>
#include <elapsedMillis.h>
#include <Vector.h>

#include "AIBus.h"

#ifndef aibus_handler_h
#define aibus_handler_h

#define AI_DELAY_U 100
#define AI_DELAY_M 2
#define L_WAIT 20
#define AI_WAIT 5
#define RX_TIMER 200

#define REPEAT_DELAY 100
#define MAX_REPEAT 16

#ifndef UINT32_MAX
#define UINT32_MAX 0xFFFFFFFF
#endif

#ifndef AI_CACHE_SIZE
#define AI_CACHE_SIZE 16
#endif

enum aibus_read_result_t : int8_t {
	AIBUS_READ_OK_SERIAL,
	AIBUS_READ_OK_CACHED,
	AIBUS_READ_OK_MULTIPLE,
	AIBUS_READ_NODATA,
	AIBUS_READ_INCOMPLETE,
	AIBUS_READ_TIMEOUT,
	AIBUS_READ_INVALID_CHECKSUM,
	AIBUS_READ_MULTIPLE_TIMEOUT,
	AIBUS_READ_INVALID_MULTIPLE,
};

class AIBusHandler {
public:
	AIBusHandler(Stream* serial, const int8_t rx_pin, const uint8_t id, const unsigned int ai_cache_size = AI_CACHE_SIZE);
	#ifndef AIBUS_HANDLER_COMPACT
	AIBusHandler(Stream* serial, const int8_t rx_pin, const uint8_t id, const unsigned int ai_cache_size, const unsigned int tx_cache_size);
	#endif
	~AIBusHandler();

	virtual int dataAvailable(const bool cache = true);

	virtual bool readAIData(AIData* ai_d);
	virtual bool readAIData(AIData* ai_d, const bool cache, const bool multi = true);

	virtual aibus_read_result_t readAIDataErr(AIData* ai_d);
	virtual aibus_read_result_t readAIDataErr(AIData* ai_d, const bool cache, const bool multi = true);

	virtual bool readAIData(AIData* ai_d, uint8_t* data, const uint8_t d_l);

	virtual bool writeAIData(AIData* ai_d);
	virtual bool writeAIData(AIData* ai_d, const bool acknowledge);
	virtual void sendAcknowledgement(const uint8_t sender, const uint8_t receiver);
	virtual void flush();

	virtual bool getCacheFull();

	#ifndef AIBUS_HANDLER_COMPACT
	void setAckCache(const int limit, const bool auto_off = true);
	void disableAckCache();
	virtual void awaitCachcedAcknowledgment(const unsigned long wait = 100);
	#endif

	virtual void requestResend(const uint8_t r);
	virtual void requestResend(const uint8_t s, const uint8_t r);
	
	virtual void cacheMessage(AIData* ai_msg);
	virtual bool cachePending(const uint8_t id);

	void clearSerial();
	#ifndef AIBUS_HANDLER_COMPACT
	void setMultiCacheLimit(const int limit);
	void setAllowStaggeredMulti(const bool allow);
	#endif
protected:
	Stream* ai_serial;
	int8_t rx_pin = -1;

	#ifndef AIBUS_HANDLER_COMPACT
	AIData* cached_tx;
	Vector<AIData> tx_vec;
	#endif

	AIData* cached_byte;
	Vector<AIData> cached_vec;

	//Multi-message handling:
	#ifndef AIBUS_HANDLER_COMPACT
	AIData* multi_cache = nullptr;
	int multi_cache_len = -1, multi_cache_pos = 0;
	elapsedMillis last_multi_message;
	int multi_cache_limit = 5;

	bool allow_staggered_multi = true;

	//Staggered acknowledgments:
	AIData* ack_cache = nullptr;
	Vector<AIData> ack_cache_vec;
	int* ack_cache_count = nullptr;
	Vector<int> ack_cache_count_vec;
	int ack_cache_len = -1;

	bool auto_ack_cache_off = false;
	#endif
	
	uint8_t id;

	virtual bool awaitAcknowledgement(AIData* ai_d, const int limit = MAX_REPEAT);
	virtual bool writeAIBusToSerial(AIData* ai_d, const bool acknowledge, const bool allow_ack_cache = true);

	virtual bool getID(const uint8_t id);
};

bool getInitMessage(AIData* ai_d);
bool getPoweroffMessage(AIData* ai_d);

bool getPositiveResult(const aibus_read_result_t result);

#endif
