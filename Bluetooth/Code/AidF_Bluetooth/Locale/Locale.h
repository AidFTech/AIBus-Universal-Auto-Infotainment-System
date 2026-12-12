#include "Locale_Common.h"

#ifndef locale_h
#define locale_h

enum bta_text_index : uint8_t {
	//Header Messages
	LOCALE_STRING_PHONE_NOT_CONNECTED,
	LOCALE_STRING_PHONE_CONNECTED,
	LOCALE_STRING_IN_CALL,
	LOCALE_STRING_DIALING,
	LOCALE_STRING_ALERTING,
	LOCALE_STRING_HOLD,
	LOCALE_STRING_INCOMING,
	LOCALE_STRING_DISCONNECTED,

	//IMID headers:
	LOCALE_STRING_IMID_TRACK,
	LOCALE_STRING_IMID_ARTIST,
	LOCALE_STRING_IMID_ALBUM,
};

static const char* TEXT_ENG[] {
	//Header Messages
	"No Phone Connected",
	"Phone",
	"In Call",
	"Dialing",
	"Ringing",
	"Hold",
	"Incoming Call",
	"Hanging Up",

	//IMID headers:
	"TRACK",
	"ARTIST",
	"ALBUM",
};

enum bta_menu_index : uint8_t {
	//Main Menu, no phone
	MENU_INDEX_MAIN_NC,
	MENU_INDEX_MAIN_NC_PAIR_ON,
	MENU_INDEX_MAIN_NC_DEVICE_LIST,

	//Main Menu, phone
	MENU_INDEX_MAIN,
	MENU_INDEX_MAIN_SPEED_DIAL,
	MENU_INDEX_MAIN_DIAL_PAD,
	MENU_INDEX_MAIN_CONTACT_LIST,
	MENU_INDEX_MAIN_RECENT_CALLS,
	MENU_INDEX_MAIN_DISCONNECT,

	//Main Menu, in call
	MENU_INDEX_MAIN_IN_CALL,
	MENU_INDEX_MAIN_IN_CALL_END,
	MENU_INDEX_MAIN_IN_CALL_TOUCH_TONES,
	MENU_INDEX_MAIN_IN_CALL_TRANSFER,

	//Main Menu, incoming call
	MENU_INDEX_MAIN_INCOMING,
	MENU_INDEX_MAIN_INCOMING_ACCEPT,
	MENU_INDEX_MAIN_INCOMING_DECLINE,

	//Audio Menu
	MENU_INDEX_AUDIO,
	MENU_INDEX_AUDIO_SCROLL_INFO,
	MENU_INDEX_AUDIO_AUTOSTART,
	MENU_INDEX_AUDIO_FLASH,
	MENU_INDEX_AUDIO_EXT_SETTINGS,

	MENU_INDEX_DEVICE_LIST,

	MENU_INDEX_LEN,
};

static const bta_menu_index MENU_START_INDEX[] = {
	MENU_INDEX_MAIN_NC,
	MENU_INDEX_MAIN,
	MENU_INDEX_MAIN_IN_CALL,
	MENU_INDEX_MAIN_INCOMING,
	MENU_INDEX_AUDIO,
	MENU_INDEX_DEVICE_LIST,
	MENU_INDEX_LEN,
};

static const char* MENUS_ENG[] {
	//Main Menu, no phone
	"",
	"Pairing On",
	"Device List",

	//Main Menu, phone
	"",
	"Speed Dial",
	"Dial Pad",
	"Contacts",
	"Recent Calls",
	"Disconnect",

	//Main Menu, in call
	"",
	"End",
	"Touch Tones",
	"Handset Mode",

	//Main Menu, incoming
	"",
	"Answer",
	"Decline",

	//Audio Menu
	"Bluetooth Settings",
	"Scroll Info Text",
	"Auto Music Start",
	"Flash Song Title on Change",
	"Audio Settings",

	//Device List
	"Device List"
};

const char* getString(const bta_text_index index, const uint8_t locale);
MenuList getMenu(const bta_menu_index index, const uint8_t locale);

#endif