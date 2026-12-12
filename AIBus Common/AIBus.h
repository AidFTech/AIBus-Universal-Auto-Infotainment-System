#include <stdint.h>

#ifndef aibus_h
#define aibus_h

#define AI_BAUD 115200

#define AIDATA_LIMIT (0x20)

#define ID_NAV_COMPUTER 0x1
#define ID_NAV_SCREEN 0x7

#define ID_COMPUTER_PROXY 0x2
#define ID_DISPLAY_DAEMON 0x3
#define ID_CD 0x4
#define ID_CDC 0x6
#define ID_RADIO 0x10
#define ID_IMID_SCR 0x11
#define ID_TAPE 0x13
#define ID_XM 0x19
#define ID_GPS_ANTENNA 0x3B
#define ID_CANSLATOR 0x57
#define ID_PARKING_SENSOR 0x60
#define ID_CAMERA 0x61
#define ID_AMPLIFIER 0x6A
#define ID_STEERING_CTRL 0x6F
#define ID_ANDROID_AUTO 0x8E
#define ID_PHONE 0xC8
#define ID_USB_MEDIA 0xC9
#define ID_LIGHT_CONTROL 0xD0

#define WAIT_TIME 500

struct AIData {
	uint8_t* data;
	uint8_t sender, receiver;
	unsigned int l;
	
	AIData();
	AIData(unsigned int newl, const uint8_t sender, const uint8_t receiver);
	AIData(unsigned int newl, const uint8_t sender, const uint8_t receiver, uint8_t* data);
	AIData(const AIData &copy);
	~AIData();
	
	uint8_t& operator[](int i);
	AIData& operator=(const AIData &copy);
	
	void refreshAIData(unsigned int newl, const uint8_t sender, const uint8_t receiver);
	void refreshAIData(AIData newd);
	void refreshAIData(uint8_t* data);
	
	uint8_t getChecksum();
	void getBytes(uint8_t* b);
};

bool checkValidity(uint8_t* b, const unsigned int l);
bool checkDestination(AIData* ai_b, uint8_t dest_id);

uint8_t getChecksum(AIData*ai_b);

void bytesToAIData(AIData* ai_b, uint8_t* b);
void bytesToAIData(AIData* ai_b, uint8_t* b, const int l);

#endif
