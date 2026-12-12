#include <SDL2/SDL.h>
#include <string>
#include <sstream>

#include "Background/Nav_Background.h"
#include "AidF_Color_Profile.h"
#include "Text_Box.h"
#include "AIBus/AIBus.h"
#include "Window/Nav_Window.h"
#include "Window/Attribute_List.h"
#include "Serial_AIBus_Handler.h"

#include "Window/Consumption_Window.h"
#include "Window/Settings_Main_Window.h"
#include "Window/Settings_Display_Window.h"
#include "Window/Settings_Info_Window.h"
#include "Window/Settings_Color_Window.h"
#include "Window/Settings_Color_Picker.h"
#include "Window/Settings_Clock_Window.h"
#include "Window/Settings_Clock_Set_Window.h"
#include "Window/Settings_Ext_Window.h"
#include "Window/Settings_Secret_Window.h"
#include "Window/Intro_Window.h"

#include "Vehicle_Information/Vehicle_Info_Parameters.h"
#include "Vehicle_Information/Vehicle_Info_Window.h"

#include "Map/Map_Main_Window.h"
#include "Map/Nav_Parameters.h"

#include "Window/Mirror_Window.h"

#ifndef nav_window_handler_h
#define nav_window_handler_h

#define CLOCK_HEIGHT 40
#define CLOCK_SPACING 25

using namespace std;

class Window_Handler {
public:
	Window_Handler(SDL_Renderer* renderer, Background* br, const uint16_t lw, const uint16_t lh, AidFColorProfile* active_profile, SerialAIBusHandler* aibus_handler);
	~Window_Handler();

	void drawWindow();
	void clearWindow();
	void drawClockHeader();

	Background* getBackground();
	uint16_t getWidth();
	uint16_t getHeight();

	void setText(std::string text, const uint8_t pos);
	void setAudioText(std::string text);

	void refresh();

	SDL_Renderer* getRenderer();
	AidFColorProfile* getColorProfile();

	AttributeList* getAttributeList();
	InfoParameters* getVehicleInfo();
	NavParameters* getNavParameters();

	SerialAIBusHandler* getSerialAIBusHandler();
	
	NavWindow* getLastWindow();
	NavWindow* getActiveWindow();

	void setActiveWindow(NavWindow* new_window, const bool delete_last);

	void checkNextWindow(NavWindow* audio_window, NavWindow* phone_window, NavWindow* main_window);
private:

	bool delete_last = true, delete_active = true;

	SDL_Renderer* renderer;
	Background* br;
	AidFColorProfile* color_profile;

	uint16_t w, h;

	TextBox header_box[3];
	TextBox audio_header;

	std::string audio_text = "";
	
	NavWindow* active_window = nullptr, *last_window = nullptr;
	AttributeList attribute_list;
	InfoParameters vehicle_info_paramters;
	NavParameters nav_parameters;

	SerialAIBusHandler* aibus_handler;
};

#endif
