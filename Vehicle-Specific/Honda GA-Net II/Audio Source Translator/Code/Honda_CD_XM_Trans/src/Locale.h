#include <stdint.h>

#include "Locale_Common.h"

#ifndef locale_h
#define locale_h

enum translator_text_index : unsigned int {
	//Generic strings:
	LOCALE_STRING_NO_DATA,

	//CD strings:
	LOCALE_STRING_CD_TRACK,
	LOCALE_STRING_CD_ARTIST,
	LOCALE_STRING_CD_ALBUM,
	LOCALE_STRING_CD_FOLDER,
	LOCALE_STRING_CD_FILE,

	//XM strings:
	LOCALE_STRING_XM_SONG,
	LOCALE_STRING_XM_ARTIST,
	LOCALE_STRING_XM_CHANNEL,
	LOCALE_STRING_XM_GENRE,
};

static const char* TEXT_ENG[] {
	//Generic strings:
	"No Data",
	
	//CD strings:
	"Track",
	"Artist",
	"Album",
	"Folder",
	"File",

	//XM strings:
	"Song",
	"Artist",
	"Channel",
	"Genre",
};

enum translator_menu_index : menu_index_t {
	//CDC settings menu.
	MENU_INDEX_CDC_SETTINGS,
	MENU_INDEX_CDC_SETTINGS_TRACK_LIST,
	MENU_INDEX_CDC_SETTINGS_CHANGE_DISC,
	MENU_INDEX_CDC_SETTINGS_AUTOSTART,
	MENU_INDEX_CDC_SETTINGS_TEXT_IMID,
	MENU_INDEX_CDC_SETTINGS_SCROLL,
	MENU_INDEX_CDC_SETTINGS_AUDIO,

	//CDC disc menu.
	MENU_INDEX_CDC_DISC,
	MENU_INDEX_CDC_DISC_NUMBER,

	//Tape settings menu.
	MENU_INDEX_TAPE_SETTINGS,
	MENU_INDEX_TAPE_SETTINGS_FWD_START,
	MENU_INDEX_TAPE_SETTINGS_AUTO_START,
	MENU_INDEX_TAPE_SETTINGS_AUDIO,

	//XM settings menu.
	MENU_INDEX_XM_SETTINGS,
	MENU_INDEX_XM_SETTINGS_PRESETS,
	MENU_INDEX_XM_SETTINGS_DIRECT_TUNE,
	MENU_INDEX_XM_SETTINGS_CHANNEL_LIST,
	MENU_INDEX_XM_SETTINGS_MANUAL_ENTRY,
	MENU_INDEX_XM_SETTINGS_SCROLL_INFO,
	MENU_INDEX_XM_SETTINGS_AUDIO,

	//XM preset menu.
	MENU_INDEX_XM_PRESET,
	MENU_INDEX_XM_PRESET_CHANNEL,

	//XM direct tune.
	MENU_INDEX_XM_DIRECT,
	MENU_INDEX_XM_DIRECT_ENTER,

	//IMID settings.
	MENU_INDEX_IMID_SETTINGS,
	MENU_INDEX_IMID_SETTINGS_RDS,
	MENU_INDEX_IMID_SETTINGS_VOLUME,
	MENU_INDEX_IMID_SETTINGS_CD_TEXT,
	MENU_INDEX_IMID_SETTINGS_LENGTH,

	MENU_INDEX_IMID_CHARACTER,
	MENU_INDEX_IMID_CHARACTER_8,
	MENU_INDEX_IMID_CHARACTER_10,
	MENU_INDEX_IMID_CHARACTER_12,

	//General secret settings.
	MENU_INDEX_SECRET,
	MENU_INDEX_SECRET_DEBUG,

	//GA-Net Test Mode
	MENU_INDEX_GANET_TEST,
	MENU_INDEX_GANET_TEST_OFF,
	MENU_INDEX_GANET_TEST_RX,
	MENU_INDEX_GANET_TEST_TX0,
	MENU_INDEX_GANET_TEST_TX1,

	//Secret IMID settings.
	MENU_INDEX_SECRET_IMID,
	MENU_INDEX_SECRET_IMID_VEHICLE,

	//Vehicle setting.
	MENU_INDEX_VEHICLE,
	MENU_INDEX_VEHICLE_CIVIC_CRV,
	MENU_INDEX_VEHICLE_ACCORD,
	MENU_INDEX_VEHICLE_PILOT_RIDGELINE,
	MENU_INDEX_VEHICLE_OLD,

	MENU_INDEX_LEN
};

static const translator_menu_index MENU_START_INDEX[] = {
	MENU_INDEX_CDC_SETTINGS,
	MENU_INDEX_CDC_DISC,
	MENU_INDEX_TAPE_SETTINGS,
	MENU_INDEX_XM_SETTINGS,
	MENU_INDEX_XM_PRESET,
	MENU_INDEX_XM_DIRECT,
	MENU_INDEX_IMID_SETTINGS,
	MENU_INDEX_IMID_CHARACTER,
	MENU_INDEX_SECRET,
	MENU_INDEX_GANET_TEST,
	MENU_INDEX_SECRET_IMID,
	MENU_INDEX_VEHICLE,
};

static const char* MENUS_ENG[] = {
	//CDC settings menu.
	"CDC Settings",
	"Track List",
	"Change Disc",
	"Auto Start",
	"CD Text on IMID",
	"Scroll Info Text",
	"Audio Settings",

	//CDC disc menu.
	"Select Disc",
	"Disc ",

	//Tape settings menu.
	"Tape Settings",
	"Start in Forward Mode",
	"Auto Start",
	"Audio Settings",

	//XM settings menu.
	"XM Tuner Settings",
	"Presets",
	"Direct Tune",
	"Channel List",
	"Manual Entry",
	"Scroll Info Text",
	"Audio Settings",

	//XM preset menu.
	"Select Preset",
	". CH",

	//XM direct tune menu.
	"Enter Channel Number",
	"Enter",

	//IMID Settings
	"IMID Settings (Audio)",
	"Display RDS",
	"Display Volume Bar",
	"Display CD Text",
	"Allowed Character Count",

	"Character Count",
	"8",
	"10",
	"12",

	//Secret Settings
	"GA-Net Configuration",
	"GA-Net Test Mode",

	//GA-Net Test Mode
	"GA-Net Test Mode",
	"Off (Normal Operation)",
	"RX",
	"TX Bit 0",
	"TX Bit 1",

	//Secret IMID Settings
	"IMID Configuration",
	"Vehicle",

	//Vehicle Settings
	"Vehicle",
	"2012-2015 Civic/-2016 CR-V",
	"2013-2017 Accord/Accord Crosstour with IMID",
	"2016-2022 Pilot/2017- Ridgeline",
	"Pre-IMID Honda"
};

MenuList getMenu(const translator_menu_index index, const uint8_t locale);
const char* getString(const translator_text_index index, const uint8_t locale);

#endif
