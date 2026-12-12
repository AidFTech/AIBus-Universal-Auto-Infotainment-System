#include "En_IEBus_Handler.h"
#include "AIBus_Handler.h"
#include "Handshakes.h"
#include "BCD_to_Dec.h"
#include "Parameter_List.h"
#include "Honda_Source_Handler.h"
#include "Honda_IMID_Handler.h"

#include "Locale.h"

#include "IE_CD_Status.h"

#ifndef __AVR__
#define __AVR__
#endif
#include "Text_Split.h"

#include "Trans_EEPROM.h"

#include <stdint.h>
#include <Arduino.h>
#include <Vector.h>
#include <elapsedMillis.h>

#ifndef honda_cd_handler
#define honda_cd_handler

#define RESEND_CACHE_SIZE 4

#define BUTTON_FF 0x90
#define BUTTON_FR 0x91
#define BUTTON_TRACK_NEXT 0x92
#define BUTTON_TRACK_PREV 0x93
#define BUTTON_TRACK_CHANGE 0x94
#define BUTTON_UP 0x95
#define BUTTON_DOWN 0x96
#define BUTTON_DISC_CHANGE 0x97
#define BUTTON_PAUSE_RESUME 0x98
#define BUTTON_SCAN 0x9B
#define BUTTON_REPEAT 0x9C
#define BUTTON_RANDOM 0x9D

#define FRFF_INTERVAL 500
#define DISC_COUNT 6

#define TEXT_SONG 1
#define TEXT_ARTIST 2
#define TEXT_ALBUM 0
#define TEXT_FOLDER 3
#define TEXT_FILE 4
#define TEXT_NONE -1
#define TEXT_INFO_MESSAGE -2

#define TEXT_MODE_BLANK 0 //Any CD text absent.
#define TEXT_MODE_WITH_TEXT 1 //CD text present.
#define TEXT_MODE_MP3 2 //MP3 ID3 text present.

#define TEXT_REFRESH_TIMER 200
#define DISPLAY_INFO_TIMER 750
#define SCROLL_TIMER 300
#define SCROLL_TIMER_0 600
#define SCROLL_TIMER_FULL 3000
#define FUNCTION_CHANGE_TIMER 2500
#define SHORT_CHANGE_TIMER 5

#ifdef HW_IEBUS
#define TEXT_REQUEST_TIMER 1500
#define MP3_REQUEST_TIMER 4000
#else
#define MP3_REQUEST_TIMER 1500
#endif

#define SPLIT_COUNT 5

#define MENU_SELECT_DISC 0x16

#ifndef HW_IEBUS
#define IMID_REFRESH_CLEAR (1<<0)
#define COMMAND_WRITE_IMID_TRACK_MSG (1<<1)

#define COMMAND_WRITE_RADIO_TRACK_MSG (1<<0)
#define COMMAND_WRITE_NAV_TRACK_MSG (1<<1)
#define COMMAND_WRITE_TIME_MESSAGES (1<<2)
#define COMMAND_WRITE_FUNCTION (1<<3)

#define COMMAND_CLEAR_TEXT_SONG (1<<0)
#define COMMAND_CLEAR_TEXT_ARTIST (1<<1)
#define COMMAND_CLEAR_TEXT_ALBUM (1<<2)
#define COMMAND_CLEAR_TEXT_FOLDER (1<<3)
#define COMMAND_CLEAR_TEXT_FILE (1<<4)
#endif

class HondaCDHandler : public HondaSourceHandler {
public:
	HondaCDHandler(EnIEBusHandler* ie_driver, AIBusHandler* ai_driver, ParameterList* parameter_list, HondaIMIDHandler *imid_handler);
	void loop();

	void interpretCDMessage(IE_Message* the_message, const bool listen = true);
	void readAIBusMessage(AIData* the_message);
	
	void sendSourceNameMessage();

	void refreshSource();

	void sendNextTrackMessage();
	void sendPrevTrackMessage();
	void sendPauseMessage();
	void sendButtonByte(const uint8_t byte_msg);

private:
	uint8_t disc = 0, track = 0, folder_num = 0;
	int16_t timer = -1;

	uint8_t ai_cd_status = 0;

	#ifndef HW_IEBUS
	uint8_t imid_cmd = 0; //Pending IMID command.
	uint8_t track_cmd = 0; //Pending track command.
	uint8_t clear_text_cmd = 0; //Clear text command.
	#endif

	uint8_t text_mode = TEXT_MODE_BLANK; //Whether or not CD text is present.

	char song_title[33];
	char artist[33];
	char album[33];
	char filename[33];
	char folder[33];

	uint8_t song_title_stage = 0, artist_stage = 0, album_stage = 0, folder_stage = 0, filename_stage = 0;
	bool song_title_change = false, artist_change = false, album_change = false, folder_change = false, filename_change = false;

	bool autostart = false;
	bool setting_changed = false;

	//IMID text resend cache.
	String resend_cache[RESEND_CACHE_SIZE];
	Vector<String> resend_cache_vec;

	String resend_text = "";

	uint8_t resend_field_cache[RESEND_CACHE_SIZE];
	Vector<uint8_t> resend_field_cache_vec;

	#ifdef HW_IEBUS
	elapsedMillis text_request_timer;
	#else
	//Timer to send all CD-text info to the IMID if it is connected, to prevent hanging.
	bool text_timer_enabled = false, text_timer_song = false, text_timer_artist = false, text_timer_album = false, text_timer_folder = false, text_timer_file = false;
	elapsedMillis text_timer, text_request_timer;
	#endif

	//Timer to change the IMID screen to single CD to ensure text function.
	bool function_timer_enabled = false, use_function_timer = true;
	elapsedMillis function_timer;

	//Timer to scroll the info text.
	bool display_timer_enabled = false;
	elapsedMillis display_timer, scroll_timer;
	int8_t display_parameter = TEXT_NONE, scroll_state = 0;
	bool split = false;

	//Timer to change the disc.
	bool disc_change_timer_enabled = false;
	elapsedMillis disc_change_timer;
	uint8_t disc_change_disc = 0;
	
	//Timer to display info.
	bool info_change_enabled = false, text_timer_info_change = false;
	elapsedMillis info_change_timer;

	//Timer to display repeat/random/scan.
	bool mode_timer_enabled = false;
	elapsedMillis mode_timer;

	//Manual refresh timer.
	//elapsedMillis refresh_timer;

	//Timer to check for second count.
	elapsedMillis second_timer;
	#ifdef HW_IEBUS
	bool second_sent = false;
	#endif

	HondaIMIDHandler* imid_handler;

	bool fr = false, ff = false; //True if actively fast-searching a disc.
	elapsedMillis ff_fr_timer;
	
	void sendButtonMessage(const uint8_t button);
	void sendButtonMessage(const uint8_t button, const uint8_t state);
	void sendAICDStatusMessage(const uint8_t recipient);
	void sendAICDTextMessage(const uint8_t recipient, const uint8_t field);

	void startTextTimer(const uint8_t field);
	void sendTextRequest();

	void sendSourceNameMessage(const uint8_t id);

	//Send info to the nav computer, i.e. ID 1.
	void sendCDTrackMessage();
	void sendCDTrackMessage(const bool track);
	void sendCDTimeMessage();
	void sendCDTextMessage(const uint8_t field, const bool refresh);
	void sendCDLoadWaitMessage(const uint8_t message_type);

	//Send info to the IMID, i.e. ID 11.
	void sendCDIMIDTrackandTimeMessage();
	void sendCDIMIDTextMessage(const uint8_t field, String meta_text);

	void incrementInfo();
	void sendIMIDInfoMessage();
	void sendIMIDInfoMessage(const bool resend);
	void sendIMIDInfoMessage(String text);

	void sendIMIDInfoHeader(String text);

	void clearCDText(const bool song_title, const bool artist, const bool album, const bool folder, const bool file);
	void clearAICDText(const bool song_title, const bool artist, const bool album, const bool folder, const bool file);
	void clearExternalCDIMID(const bool album);

	void sendFunctionTextMessage();

	//Menu stuff:
	void createCDMainMenu();
	void createCDMainMenuOption(const uint8_t option);
	void createCDChangeDiscMenu();
	void createCDChangeDiscMenuOption(const uint8_t option);

	#ifndef HW_IEBUS
	//Internal:
	void handleAIBus(AIData* msg);
	void handleIEBus(IE_Message* msg, const bool listen = true);
	void listenForIEBus(const unsigned long wait = 500, const bool single_msg = true);
	void handleIMIDAIBus(AIData* msg);
	#endif
};

#endif
