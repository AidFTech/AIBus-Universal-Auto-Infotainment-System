#include <stdint.h>
#include <elapsedMillis.h>
#include <Vector.h>

#include "IEBus.h"

#ifndef parameter_list_h
#define parameter_list_h

#define MENU_TAPE 0x13
#define MENU_CD 0x6
#define MENU_XM 0x19
#define MENU_RADIO 0x10
#define MENU_IMID 0x11
#define MENU_IMID_CHARACTER 0x12

#define MENU_SECRET 0x80
#define MENU_SECRET_DEBUG 0x81

#define SCREEN_REQUEST_TIMER 5000
#define RADIO_PING_WAIT 7500

#define LAST_IEBUS_WAIT 500

enum phone_state_t : uint8_t {
	PHONE_STATE_END = 0,
	PHONE_STATE_ACTIVE,
	PHONE_STATE_HOLD,
	PHONE_STATE_DIAL,
	PHONE_STATE_RING,
	PHONE_STATE_INCOMING,
	PHONE_STATE_WAITING,
};

struct ParameterList {
	bool power_on = false;

	uint8_t hour = 0, minute = 0, date = 0, month = 0;
	uint16_t year = 2011;

	bool display_24h = true;
	
	uint16_t vehicle_speed = 0;
	bool computer_connected = false, screen_connected = false, radio_connected = false, mirror_connected = false, canslator_connected = false;
	bool imid_connected = false;

	bool* imid_cd_text = nullptr, cd_text_changed = false;

	uint8_t key_position = 0, door_position = 0;

	int8_t audio_pin = -1;

	uint8_t locale = 0;

	uint8_t external_imid_char = 0, external_imid_lines = 0;
	bool external_imid_tape = false, external_imid_cd = false, external_imid_xm = false;

	bool first_cd = false, first_tape = false, first_xm = false, first_imid = false;
	
	uint8_t active_source = 0x0, active_subsource = 0x0;
	uint8_t active_menu = 0;

	uint16_t screen_w = 800, screen_h = 480;
	elapsedMillis *screen_request_timer;

	bool has_dimensions = false;

	phone_state_t phone_state = PHONE_STATE_END;

	uint8_t secret_setting_id = 0x6;
	
	elapsedMillis last_iebus_msg = 0;
	IE_Message ie_cache[16];
	Vector<IE_Message> ie_cache_vec;

	elapsedMillis radio_ping_timer = 0; //To keep track of when the last 40 or 70 message was.
};

#endif
