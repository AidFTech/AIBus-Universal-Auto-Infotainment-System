#include "Phone_Window.h"
#include <SDL2/SDL_render.h>

PhoneWindow::PhoneWindow(AttributeList *attribute_list) : NavWindow(attribute_list) {
	main_area_box[0] = new TextBox(this->renderer, title_area_x + 64, title_area_y, this->w - (title_area_x + 64), area_h, ALIGN_H_L, ALIGN_V_M, 50, &this->color_profile->text);
	for(uint8_t i=1;i<6;i+=1)
		main_area_box[i] = new TextBox(this->renderer, title_area_x, main_area_y + main_area_height*i, full_area_w, area_h, ALIGN_H_L, ALIGN_V_M, 36, &this->color_profile->text);
	
	for(uint8_t i=0;i<2;i+=1)
		subtitle_area_box[i] = new TextBox(this->renderer, this->w - title_area_x - SUB_AREA_WIDTH, sub_area_y + sub_area_height*(1-i%2), SUB_AREA_WIDTH, sub_area_height, ALIGN_H_R, ALIGN_V_M, 26, &this->color_profile->text);
	subtitle_area_box[2] = new TextBox(this->renderer, title_area_x + 71, title_area_y + area_h, half_area_w, sub_area_height, ALIGN_H_L, ALIGN_V_M, 29, &this->color_profile->text);

	//Clear all the "changed" bools.
	for(uint8_t i=0;i<6;i+=1)
		main_area_change[i] = false;
	
	for(uint8_t i=0;i<3;i+=1)
		subtitle_area_change[i] = false;

	for(uint8_t i=0;i<5;i+=1)
		menu_area_change[i] = false;

	this->side_menu = new NavMenu(this->attribute_list, this->w/2, main_area_y + main_area_height, this->w/2, main_area_height, 5, ALIGN_H_R, 36, 5, false, "");

	uint8_t phone_img_data[sizeof(image_data_Phone)];
	for(int i=0;i<sizeof(image_data_Phone);i+=1)
		phone_img_data[i] = image_data_Phone[i];

	SDL_Surface* phone_surface = SDL_CreateRGBSurfaceWithFormatFrom(phone_img_data, 64, 82, 1, (64+7)/8, SDL_PIXELFORMAT_INDEX1MSB);
	SDL_Color colors[] = {{0,0,0,0}, getSDLColor(attribute_list->color_profile->text)};
	SDL_SetPaletteColors(phone_surface->format->palette, colors, 0, 2);

	this->phone_texture = SDL_CreateTextureFromSurface(renderer, phone_surface);
	SDL_SetTextureBlendMode(this->phone_texture, SDL_BLENDMODE_BLEND);

	SDL_FreeSurface(phone_surface);

	refresh_timer = *attribute_list->timer;
}

PhoneWindow::~PhoneWindow() {
	delete this->side_menu;

	if(this->settings_menu != NULL)
		delete this->settings_menu;

	for(uint8_t i=0;i<6;i+=1)
		delete this->main_area_box[i];
	
	for(uint8_t i=0;i<3;i+=1)
		delete this->subtitle_area_box[i];

	if(phone_texture != NULL)
		SDL_DestroyTexture(phone_texture);
}

//Object loop function.
void PhoneWindow::loop() {
	if(use_refresh_timer && *attribute_list->timer - refresh_timer > PHONE_REFRESH_TIMER) {
		refresh_timer = *attribute_list->timer;
		use_refresh_timer = false;

		refreshPhoneScreen();
	}
}

void PhoneWindow::drawWindow() {
	if(!this->active)
		return;

	if(this->settings_menu == NULL || !this->settings_menu_active) {
		main_area_box[0]->drawText();
		if(!settings_menu_prep) {
			this->side_menu->drawMenu();

			for(uint8_t i=1;i<6;i+=1)
				main_area_box[i]->drawText();

			for(uint8_t i=0;i<3;i+=1)
				subtitle_area_box[i]->drawText();
		}

		SDL_Rect phone_rect = {title_area_x, title_area_y, 64, 82};
		SDL_RenderCopy(this->renderer, this->phone_texture, NULL, &phone_rect);
	} else {
		if(this->settings_menu->getY() >= title_area_y + area_h + sub_area_height) {
			main_area_box[0]->drawText();
			for(uint8_t i=0;i<3;i+=1)
				subtitle_area_box[i]->drawText();
		}
		
		this->settings_menu->drawMenu();
	}
}

void PhoneWindow::refreshWindow() {
	for(uint8_t i=0;i<6;i+=1)
		main_area_box[i]->renderText();

	for(uint8_t i=0;i<3;i+=1)
		subtitle_area_box[i]->renderText();

	if(this->side_menu != NULL)
		this->side_menu->refreshItems();
	if(this->settings_menu != NULL)
		this->settings_menu->refreshItems();

	uint8_t phone_img_data[sizeof(image_data_Phone)];
	for(int i=0;i<sizeof(image_data_Phone);i+=1)
		phone_img_data[i] = image_data_Phone[i];

	SDL_Surface* phone_surface = SDL_CreateRGBSurfaceWithFormatFrom(phone_img_data, 64, 82, 1, (64+7)/8, SDL_PIXELFORMAT_INDEX1MSB);
	SDL_Color colors[] = {{0,0,0,0}, getSDLColor(attribute_list->color_profile->text)};
	SDL_SetPaletteColors(phone_surface->format->palette, colors, 0, 2);

	if(phone_texture != NULL && phone_texture != nullptr) {
		SDL_DestroyTexture(phone_texture);
		phone_texture = NULL;
	}

	this->phone_texture = SDL_CreateTextureFromSurface(renderer, phone_surface);
	SDL_SetTextureBlendMode(this->phone_texture, SDL_BLENDMODE_BLEND);

	SDL_FreeSurface(phone_surface);
}

//Exit window function.
void PhoneWindow::exitWindow() {
	if(this->settings_menu_active) {
		this->settings_menu_active = false;
		this->settings_menu_prep = false;
		this->dial_pad_active = false;

		if(settings_menu != NULL) {
			delete this->settings_menu;
			this->settings_menu = NULL;
		}

		sendMenuClose();
	}

	if(attribute_list->timer != nullptr)
		last_exit = *attribute_list->timer;
}

//Handle an AIBus message. Return true if the message is meant for the phone screen.
bool PhoneWindow::handleAIBus(AIData* msg) {
	SerialAIBusHandler* aibus_handler = this->attribute_list->aibus_handler;

	if(msg->data[0] == 0x21 && msg->data[1] == 0xA5) { //Write data.
		this->interpretPhoneScreenChange(msg);
		return true;
	} else if(msg->sender == ID_PHONE && msg->l >= 2 && msg->data[0] == 0x2B) { //Menu command.
		if(!active)
			return false;

		if(msg->data[1] == 0x50) { //Initialize a new phone menu.
			if(this->settings_menu_active) {
				uint8_t data[] = {0x2B, 0x40};
				AIData no_menu_msg(2, ID_NAV_COMPUTER, msg->sender, data);

				aibus_handler->writeAIData(&no_menu_msg);
			} else {
				if(active || (*attribute_list->timer - last_exit) > 300)
					this->initializeSettingsMenu(msg);
				else { //Deny.
					uint8_t data[] = {0x2B, 0x40};
					AIData no_menu_msg(sizeof(data), ID_NAV_COMPUTER, msg->sender, data);

					aibus_handler->writeAIData(&no_menu_msg);
				}
			}
		} else if(msg->l >= 3 && msg->data[1] == 0x51 && this->settings_menu != NULL) { //Add a menu entry.
			if(!this->settings_menu_active && !this->settings_menu_prep)
				return false;

			const uint8_t entry = msg->data[2];
			std::string entry_name = "";
			
			for(uint8_t i=0;i<msg->l-3;i+=1)
				entry_name += msg->data[i+3];
			
			this->settings_menu->setItem(entry_name, entry);
		} else if(msg->l >= 3 && msg->data[1] == 0x52 && this->settings_menu != NULL) { //Display the menu.
			if(!this->settings_menu_active && !this->settings_menu_prep)
				return false;
				
			if(!active) {
				if(attribute_list->phone_active && attribute_list->phone_type != 0 && attribute_list->mirror_connected) {
					uint8_t mirror_off_data[] = {0x48, 0x8E, 0x0};
					AIData mirror_off_msg(sizeof(mirror_off_data), ID_NAV_COMPUTER, ID_ANDROID_AUTO);

					mirror_off_msg.refreshAIData(mirror_off_data);
					aibus_handler->writeAIData(&mirror_off_msg, attribute_list->mirror_connected);

					attribute_list->phone_active = false;
				}
			}

			const uint8_t selection = msg->data[2];
			this->settings_menu->setSelected(selection);
			this->settings_menu->setTextItems();
			this->settings_menu_active = true;
			this->settings_menu_prep = false;
		} else if(msg->data[1] == 0x40 && this->settings_menu != NULL) { //Clear the menu.
			this->settings_menu_active = false;
			this->settings_menu_prep = false;
			this->dial_pad_active = false;

			delete this->settings_menu;
			this->settings_menu = NULL;

			sendMenuClose(msg->sender);
		} 
		return true;
	} else if(msg->sender == ID_NAV_SCREEN) { //Button pressed on screen.
		if(!this->active)
			return false;
		
		if(msg->data[0] == 0x32 && msg->data[1] == 0x7) {
			this->interpretMenuChange(msg);
			return true;
		} else if(msg->data[0] == 0x30) {
			const uint8_t button = msg->data[1], state = msg->data[2]>>6;
			if(button == 0x7 && state == 0x2) { //Enter button.
				this->handleEnterButton();
				return true;
			} else if ((button == 0x27 || (button == 0x51 && this->settings_menu_active)) && state == 0x2) { //Menu or back button.
				if(this->settings_menu_active) {
					this->settings_menu_active = false;
					this->settings_menu_prep = false;
					this->dial_pad_active = false;

					if(this->settings_menu != NULL) {
						delete this->settings_menu;
						this->settings_menu = NULL;
					}

					sendMenuClose();
					return true;
				} else
					return false;
			} else if(button == 0x51 && state == 0x2 && !this->settings_menu_active) {
				uint8_t menu_request_data[] = {0x2B, 0x4C};
				AIData menu_request_msg(sizeof(menu_request_data), ID_NAV_COMPUTER, ID_PHONE);
				menu_request_msg.refreshAIData(menu_request_data);

				aibus_handler->writeAIData(&menu_request_msg);
				return true;
			} else if(button == 0x20 && state == 0x2) { //Home button.
				this->active = false;
				this->attribute_list->next_window = NEXT_WINDOW_MAIN;
				return true;
			} else if((button == 0x28 || button == 0x29 || button == 0x2A || button == 0x2B) && state == 0x2)  {
				this->interpretMenuChange(msg);
				return true;
			} else
				return false;
		} else
			return false;
	} else if(msg->sender == ID_PHONE && msg->l >= 3 && msg->data[0] == 0x21 && msg->data[1] == 0x00) { //Special phone command.
		const uint8_t command = msg->data[2];
		if(command == 0x1) { //Window open. Why was this sent?
			return false;
		} else if(command == 0x2) { //Dial pad.
			createDialPad();
		}

		return true;
	} else
		return false;
}

void PhoneWindow::setText(const uint8_t group, const uint8_t area, std::string text) {
	if (text.compare("") == 0)
		text = " ";
	
	if(group == MAIN_AREA_GROUP && area < 6) {
		main_area_text[area] = text;
		main_area_change[area] = true;
	}
	else if(group == SUB_AREA_GROUP && area < 3) {
		subtitle_area_text[area] = text;
		subtitle_area_change[area] = true;
	}
	else if(group == BUTTON_AREA_GROUP && area < 5) {
		menu_area_text[area] = text;
		menu_area_change[area] = true;
	}

	//this->fillText(group, area);
}

//Change the phone screen.
void PhoneWindow::interpretPhoneScreenChange(AIData* ai_b) {
	if(ai_b->l < 3)
		return;

	if(ai_b->data[0] != 0x21 && ai_b->data[1] != 0xA5)
		return;

	const uint8_t group = (ai_b->data[2]&0xF0)>>4;

	if(group == 0xF) {
		if(side_menu->getFilledTextItems() > 0) {
			for(uint8_t i=1;i<6;i+=1)
				main_area_box[i]->setWidth(half_area_w);
				
			if(side_menu->getSelected() == 0)
				side_menu->incrementSelected();
		} else {
			for(uint8_t i=1;i<6;i+=1)
				main_area_box[i]->setWidth(full_area_w);
			side_menu->setSelected(0);
		}
	
		refresh_timer = *attribute_list->timer;
		use_refresh_timer = true;
		return;
	}

	if(ai_b->l < 3 || (group > 0x1 && group != 0xB))
		return;

	const uint8_t area = ai_b->data[2]&0xF;

	 //Fill a field.
	if(area >= 6)
		return;

	std::string text = "";
	for(uint8_t i=3;i<ai_b->l; i+=1)
		text += ai_b->data[i];

	setText(group, area, text);

	refresh_timer = *attribute_list->timer;
	use_refresh_timer = true;
}

void PhoneWindow::refreshPhoneScreen() {
	for(uint8_t i=0;i<6;i+=1) {
		if(main_area_change[i]) {
			fillText(MAIN_AREA_GROUP, i);
			main_area_change[i] = false;
		}
	}
	for(uint8_t i=0;i<3;i+=1) {
		if(subtitle_area_change[i]) {
			fillText(SUB_AREA_GROUP, i);
			subtitle_area_change[i] = false;
		}
	}

	bool menu_change = false;

	for(uint8_t i=0;i<5;i+=1) {
		if(menu_area_change[i]) {
			menu_change = true;
			this->side_menu->setItem(menu_area_text[i], i);
			menu_area_change[i] = false;
		}
	}
	
	if(menu_change) {
		if(side_menu->getFilledTextItems() > 0) {
			for(uint8_t i=1;i<6;i+=1)
				main_area_box[i]->setWidth(half_area_w);
			if(side_menu->getSelected() == 0)
				side_menu->incrementSelected();
		} else {
			for(uint8_t i=1;i<6;i+=1)
				main_area_box[i]->setWidth(full_area_w);
			side_menu->setSelected(0);
		}
	}
}

void PhoneWindow::fillText(const uint8_t group, const uint8_t area) {
	if(group == MAIN_AREA_GROUP) {
		if(area >= 6)
			return;

		main_area_box[area]->setText(main_area_text[area]);
		
		if(this->active)
			main_area_box[area]->drawText();
	} else if(group == SUB_AREA_GROUP) {
		if(area >= 3)
			return;
		
		subtitle_area_box[area]->setText(subtitle_area_text[area]);
		if(this->active)
			subtitle_area_box[area]->drawText();
	}
}

void PhoneWindow::interpretMenuChange(AIData* ai_b) {
	if(ai_b->sender == ID_NAV_SCREEN) {
		if(ai_b->data[0] == 0x32) {
			const bool clockwise = (ai_b->data[2]&0x10) != 0;
			const uint8_t steps = ai_b->data[2]&0xF;

			if(this->settings_menu == NULL || !this->settings_menu_active) {
				if(this->side_menu != NULL) {
					if(clockwise) {
						for(uint8_t i=0;i<steps;i+=1)
							this->side_menu->incrementSelected();
					} else {
						for(uint8_t i=0;i<steps;i+=1)
							this->side_menu->decrementSelected();
					}
				}
			} else {
				if(!clockwise) {
					for(uint8_t i=0;i<steps;i+=1)
						this->settings_menu->incrementSelected();
				} else {
					for(uint8_t i=0;i<steps;i+=1)
						this->settings_menu->decrementSelected();
				}
			}
		} else if(ai_b->data[0] == 0x30) {
			if(this->settings_menu == NULL || !this->settings_menu_active) {
				if(this->side_menu != NULL) {
					if(ai_b->data[1] == 0x29)
						this->side_menu->incrementSelected();
					else if(ai_b->data[1] == 0x28)
						this->side_menu->decrementSelected();
				}
			} else {
				int8_t control = -1;
				switch(ai_b->data[1]) {
					case 0x28:
						control = NAV_UP;
						break;
					case 0x29:
						control = NAV_DOWN;
						break;
					case 0x2A:
						control = NAV_LEFT;
						break;
					case 0x2B:
						control = NAV_RIGHT;
						break;
					default:
						return;
				}
				this->settings_menu->navigateSelected(control);
			}
		}
	}
}

void PhoneWindow::handleEnterButton() {
	SerialAIBusHandler* aibus_handler = this->attribute_list->aibus_handler;

	if(this->settings_menu_active && this->settings_menu != NULL) {
		if(this->dial_pad_active) {
			const int selected = this->settings_menu->getSelected();

			if(selected <= 13)
				incrementDialPad(selected - 1);
			else if(selected == 14)
				decrementDialPad();
			else if(selected == 15)
				dial();
		} else {
			uint8_t data[] = {0x2B, 0x60, uint8_t(this->settings_menu->getSelected())};
			AIData enter_msg(sizeof(data), ID_NAV_COMPUTER, this->settings_menu_sender, data);

			aibus_handler->writeAIData(&enter_msg);
		}
	} else {
		uint8_t data[] = {0x2B, 0x6C, uint8_t(this->side_menu->getSelected())};
		AIData enter_msg(sizeof(data), ID_NAV_COMPUTER, ID_PHONE, data);

		aibus_handler->writeAIData(&enter_msg);
	}
}

//Initialize the settings menu.
void PhoneWindow::initializeSettingsMenu(AIData* ai_b) {
	if(ai_b->l < 12)
		return;

	const uint8_t count = ai_b->data[3], rows = ai_b->data[2]&0x7F;
	const bool loop = (ai_b->data[2]&0x80) != 0;
	const int16_t x = (ai_b->data[4]<<8)|ai_b->data[5], y = (ai_b->data[6]<<8)|ai_b->data[7];
	const uint16_t w = (ai_b->data[8]<<8)|ai_b->data[9], h = (ai_b->data[10]<<8)|ai_b->data[11];
	
	std::string title = "";
	for(int i=0;i<ai_b->l-12;i+=1)
		title += char(ai_b->data[i+12]);

	this->settings_menu_sender = ai_b->sender;

	if(this->settings_menu != NULL && this->settings_menu != nullptr)
		delete this->settings_menu;

	this->settings_menu = new NavMenu(attribute_list, x, y, w, h, count, -1, h*6/7, rows, loop, title);
	settings_menu_prep = true;
}

//Create the dial pad.
void PhoneWindow::createDialPad(const string init) {
	if(settings_menu_active) {
		sendMenuClose();

		this->settings_menu_active = false;
		this->settings_menu_prep = false;

		if(settings_menu != nullptr && settings_menu != NULL) {
			delete this->settings_menu;
			this->settings_menu = NULL;
		}
	}

	dial_digits = init;

	const int button_count = 15;
	this->settings_menu = new NavMenu(attribute_list, 0, 40, attribute_list->w/(button_count/3), 40, button_count, 1, 35, 3, false, getDialString());

	for(int i=0;i<button_count;i+=1) {
		if(i < 10)
			settings_menu->setItem(to_string(i), i);
		else {
			string entry = "";
			switch(i) {
			case 10:
				entry = "*";
				break;
			case 11:
				entry = "##  ";
				break;
			case 12:
				entry = "+";
				break;
			case 13:
				entry = "#REV";
				break;
			case 14:
				entry = getString(LOCALE_STRING_DIAL, attribute_list->locale);
				break;
			}

			settings_menu->setItem(entry, i);
		}
	}

	settings_menu->setSelected(1);
	settings_menu_active = true;
	dial_pad_active = true;
	settings_menu_sender = ID_NAV_COMPUTER;
}

//Add a number to the dial pad.
void PhoneWindow::incrementDialPad(const int sym) {
	if(!dial_pad_active || settings_menu == NULL || settings_menu == nullptr)
		return;

	if(sym < 10)
		dial_digits += to_string(sym);
	else if(sym == 10)
		dial_digits += "*";
	else if(sym == 11)
		dial_digits += "#";
	else if(sym == 12)
		dial_digits += "+";
	else return;

	settings_menu->setTitle(getDialString());
}

//Remove the last number from the dial pad.
void PhoneWindow::decrementDialPad() {
	if(!dial_pad_active || settings_menu == NULL || settings_menu == nullptr)
		return;

	if(dial_digits.length() <= 0)
		return;

	dial_digits.pop_back();
	settings_menu->setTitle(getDialString());
}

//Dial the number.
void PhoneWindow::dial() {
	if(!dial_pad_active)
		return;

	AIData dial_msg(dial_digits.length() + 3, ID_NAV_COMPUTER, ID_PHONE);
	dial_msg[0] = 0x21;
	dial_msg[1] = 0x1;
	dial_msg[2] = 0x3;

	for(int i=0;i<dial_digits.length();i+=1)
		dial_msg[i+3] = uint8_t(dial_digits[i]);

	attribute_list->aibus_handler->writeAIData(&dial_msg);
	dial_digits = "";

	if(this->settings_menu != nullptr && this->settings_menu != NULL) {
		delete this->settings_menu;
		this->settings_menu = NULL;

		settings_menu_active = false;
		dial_pad_active = false;
	}
}

//Get the string to display.
string PhoneWindow::getDialString() {
	if(!this->dial_digits.empty()) {
		string dial_digits = this->dial_digits;
		
		int s = 0;

		while(s >= 0 && s < dial_digits.length()) {
			const size_t index = dial_digits.find("#", s);
			if(index >= string::npos)
				break;

			s = index + 4;
			dial_digits.replace(index, 1, "##  ");
		}

		return dial_digits;
	} else
		return getString(LOCALE_STRING_ENTER_NUMBER, attribute_list->locale);
}

void PhoneWindow::sendMenuClose() {
	this->sendMenuClose(this->settings_menu_sender);
}

void PhoneWindow::sendMenuClose(const uint8_t receiver) {
	if(receiver == ID_NAV_COMPUTER)
		return;

	AIData close_msg(2, ID_NAV_COMPUTER, receiver);
	uint8_t data[] = {0x2B, 0x40};
	close_msg.refreshAIData(data);

	this->attribute_list->aibus_handler->writeAIData(&close_msg);
}