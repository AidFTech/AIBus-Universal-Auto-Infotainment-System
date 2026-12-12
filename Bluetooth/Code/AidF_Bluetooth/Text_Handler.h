#include <string>
#include <vector>

#include <stdint.h>

#include "AIBus/AIBus.h"
#include "AIBus/Client_AIBus_Handler.h"

#include "Locale/Locale.h"

#include "Parameter_List.h"

using namespace std;

#ifndef text_handler_h
#define text_handler_h

#define TEXT_DEBUG

class TextHandler {
public:
	TextHandler(ClientAIBusHandler* aibus_handler, ParameterList* parameters);

	void writeAudioWindowText(string text, const uint8_t group, const uint8_t area, const bool refresh = true);

	void clearPhoneWindow();
	void writePhoneWindowText(string text, const uint8_t group, const uint8_t area);
	void writeSideMenuText(string text, const uint8_t entry);

	void clearMenu();
	void createDeviceListMenu(vector<string> device_names);
	void createTouchToneMenu();

	void writeNavHeaderText(string text);

	void writeMetadata(string data, const uint8_t recipient, const uint8_t line);

	void createMenu(const bool audio, const uint8_t count, const uint8_t rows, const bool loop, const string title);
	void appendMenu(const uint8_t position, const string text);
	void displayMenu(const uint8_t selected);

	#ifdef TEXT_DEBUG
	void printDebugMessage(const string msg);
	#endif
private:
	ClientAIBusHandler* aibus_handler;
	ParameterList* parameters;
};

#endif