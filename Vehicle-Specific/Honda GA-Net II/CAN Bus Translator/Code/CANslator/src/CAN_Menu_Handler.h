#include <Arduino.h>
#include <stdint.h>
#include <elapsedMillis.h>

#include "AIBus.h"
#include "AIBus_Handler.h"
#include "Parameter_List.h"
#include "Locale.h"

#ifndef can_menu_handler_h
#define can_menu_handler_h

enum active_menu_t : uint8_t {
	ACTIVE_MENU_NONE,
	ACTIVE_MENU_SETTINGS_MAIN,

	ACTIVE_MENU_SETTINGS_LIGHTING,
	ACTIVE_MENU_SETTINGS_INTERIOR_LIGHT_DIMMING,
	ACTIVE_MENU_SETTINGS_HEADLIGHT_AUTO_OFF,
	ACTIVE_MENU_SETTINGS_AUTO_SENSITIVITY,

	ACTIVE_MENU_SETTINGS_DOORS,
	ACTIVE_MENU_SETTINGS_AUTO_LOCK,
	ACTIVE_MENU_SETTINGS_LOCK_MODE,
	ACTIVE_MENU_SETTINGS_AUTO_UNLOCK,
	ACTIVE_MENU_SETTINGS_SECURITY_RELOCK,

	ACTIVE_MENU_SETTINGS_COMFORT_CONVENIENCE,
	ACTIVE_MENU_SETTINGS_HEADLIGHT_INTEGRATION,
	ACTIVE_MENU_SETTINGS_AMBIENT_LIGHTING,

	ACTIVE_MENU_SECRET_MAIN,
	ACTIVE_MENU_SECRET_TRIM,
	ACTIVE_MENU_SECRET_TRANSMISSION,
	ACTIVE_MENU_SECRET_ADDITIONAL_OPTIONS,
};

class CANMenuHandler {
public:
	CANMenuHandler(AIBusHandler* ai_handler, ParameterList* parameter_list);

	active_menu_t getActiveMenu();
	void setActiveMenu(const active_menu_t active_menu);

	void createMainSettingsMenu(const bool comfort_convenience);

	void createLightingMenu(const bool light_sensor_detected, const bool light_sensor_connected);
	void createInteriorLightDimmingMenu(const int value);
	void createHeadlightAutoOffMenu(const int value);
	void createAutoLightSensitivityMenu(const int value);

	void createDoorMenu(const bool keyless_lock_ack);
	void createAutoDoorLockMenu(const int value);
	void createDoorLockModeMenu(const int value);
	void createAutoUnlockMenu(const int value);
	void createSecurityRelockMenu(const int value);

	void createComfortConvenienceMenu(const bool light_sensor_connected, const bool rain_sensor_connected);

	void createHeadlightTempereatureMenu();
	void createAmbientLightingMenu(const bool slider_only = false);

	void createSecretMenu();
	void createTrimMenu();
	void createTransmissionMenu();
	void createAdditionalOptionsMenu();
private:
	AIBusHandler* ai_handler;
	ParameterList* parameter_list;

	active_menu_t active_menu = ACTIVE_MENU_NONE;

	bool startMenu(const uint8_t count, const uint8_t rows, const bool loop, String title);
	void appendMenu(const uint8_t position, String text);
	void displayMenu(const uint8_t selected);
	void addSlider(const uint8_t position, String text, const uint8_t slider_pos, const uint8_t slider_max, const bool selected);
	bool clearMenu();

	void createVehicleChoiceMenu(const canslator_menu_index menu_index, const active_menu_t menu_enum, const int value);
};

#endif