#include "BT_Call_Handler.h"

CallHandler::CallHandler(ClientAIBusHandler* aibus_handler, ParameterList* parameter_list, TextHandler* text_handler) {
	this->aibus_handler = aibus_handler;
	this->text_handler = text_handler;
	this->parameter_list = parameter_list;

	vector<IniList> file_settings = loadIniFile(BLUETOOTH_SETTING_FILE_PATH);
	for(auto list: file_settings) {
		if(list.title.find("Number_Format") == string::npos)
			continue;

		NumberFormat format;

		for(int s=0;s<list.l_s;s+=1) {
			if(list.str_vars[s].compare("Country") == 0) {
				string country_code = list.str_values[s];
				while(country_code.find('\"') != string::npos)
					country_code.erase(country_code.find('\"'), 1);

				format.country_code = country_code;
			} else if(list.str_vars[s].compare("Format") == 0) {
				string str_format = list.str_values[s];
				while(str_format.find('\"') != string::npos)
					str_format.erase(str_format.find('\"'), 1);

				format.formats.push_back(str_format);
			}
		}

		if(!format.country_code.empty() && !format.formats.empty())
			formats.push_back(format);
	}
}

//Loop function.
void CallHandler::loop() {
	if(parameter_list->call_state_changed) {
		text_handler->writePhoneWindowText(getStateText(), 0, 1);
		const bta_phone_state state = parameter_list->call_state;

		if(state == PHONE_STATE_INCOMING && this->state != PHONE_STATE_INCOMING) {
			uint8_t switch_data[] = {0x21, 0x0, 0x1};
			AIData switch_msg(sizeof(switch_data), ID_PHONE, ID_NAV_COMPUTER, switch_data);
			aibus_handler->writeAIData(&switch_msg);

			createIncomingCallMenu();
		} else if(state != PHONE_STATE_DISCONNECTED) {
			if(parameter_list->side_menu != SIDE_MENU_PHONE_IN_CALL)
				createMenuInCall();
		}

		if(state != this->state) {
			if(parameter_list->imid_native_phone) {
				uint8_t state_data[] = {0x21, 0x40, (uint8_t)state};
				AIData state_msg(sizeof(state_data), ID_PHONE, ID_IMID_SCR, state_data);
				aibus_handler->writeAIData(&state_msg);
			} else {
				setIMIDTimer(0);
			}
		}

		this->state = state;
		parameter_list->call_state_changed = false;
	}

	if(parameter_list->call_id_changed) {
		setPhoneNumber(parameter_list->call_line_id);
		parameter_list->call_id_changed = false;
	}

	if(call_end_queued) {
		clear();

		if(parameter_list->current_menu == BTA_MENU_TOUCH_TONES)
			text_handler->clearMenu();

		call_end_queued = false;
	}

	if(timer_queued) {
		timer_queued = false;
		setTimer(queued_time);
	}
}

//Set the call timer.
void CallHandler::setTimer(const unsigned long time) {
	string time_str = to_string(time/60);
	time_str += ':';

	const unsigned int second = time%60;
	if(second >= 10)
		time_str += to_string(second);
	else
		time_str += '0' + to_string(second);

	text_handler->writePhoneWindowText(time_str, 1, 0);
	text_handler->writeAudioWindowText(time_str, 1, 0);

	int bytes = 1;
	uint64_t data_measure = 0x100;

	while(time >= data_measure) {
		data_measure <<= 8;
		bytes += 1;
	}

	AIData radio_time_msg(1+bytes, ID_PHONE, ID_RADIO);
	radio_time_msg[0] = 0x3B;
	for(int i=0;i<bytes;i+=1)
		radio_time_msg[i+1] = (time>>(8*(bytes-i-1)))&0xFF;

	aibus_handler->writeAIData(&radio_time_msg, parameter_list->radio_connected);

	setIMIDTimer(time);
}

//Send any call ID AIBus messages.
void CallHandler::setPhoneNumber(const string number) {
	const uint8_t call_type = parameter_list->call_state == PHONE_STATE_INCOMING ? 0x1 : 0x11;

	AIData number_msg(3+number.length(), ID_PHONE, ID_NAV_COMPUTER);
	number_msg[0] = 0x21;
	number_msg[1] = call_type;
	number_msg[2] = 0x3;
	for(int i=0;i<number.length();i+=1)
		number_msg[i+3] = uint8_t(number[i]);

	aibus_handler->writeAIData(&number_msg);

	number_msg.receiver = ID_RADIO;
	aibus_handler->writeAIData(&number_msg, parameter_list->radio_connected);

	const string call_text = getStateText();

	if(!in_call && parameter_list->in_call) {
		setTimer(0);
		text_handler->writePhoneWindowText(call_text, 0, 1);
		text_handler->writePhoneWindowText(getString(LOCALE_STRING_IN_CALL, parameter_list->locale), 1, 1);
	}

	text_handler->writePhoneWindowText(formatNumberText(number), 0, 2);
	setIMIDPhoneNumber(number);
}

//Set the IMID timer and state.
void CallHandler::setIMIDTimer(const unsigned long time) {
	if(parameter_list->imid_native_phone) {
		int bytes = 1;
		uint64_t data_measure = 0x100;

		while(time >= data_measure) {
			data_measure <<= 8;
			bytes += 1;
		}

		AIData timer_msg(bytes+1, ID_PHONE, ID_IMID_SCR);
		timer_msg[0] = 0x3B;

		for(int i=0;i<bytes;i+=1)
			timer_msg[i+1] = (time>>(8*(bytes-i-1)))&0xFF;

		aibus_handler->writeAIData(&timer_msg);
	} else if(parameter_list->imid_lines > 0 && parameter_list->imid_char > 0) {
		string time_str = to_string(time/60);
		const string state_str = getStateText();
		
		if(time%60 >= 10)
			time_str += ":" + to_string(time%60);
		else
			time_str += ":0" + to_string(time%60);

		if(parameter_list->call_state != PHONE_STATE_ACTIVE)
			time_str = "";

		const int min_length = state_str.length() + time_str.length() + (time_str.empty() ? 0 : 1);

		if(time_str.empty()) {
			const int display_length = min_length <= parameter_list->imid_char ? min_length : parameter_list->imid_char;
			AIData display_msg(4 + display_length, ID_PHONE, ID_IMID_SCR);

			const unsigned int x_mid = parameter_list->imid_char > display_length ? parameter_list->imid_char/2 - display_length/2 : 0;
			const unsigned int y_mid = parameter_list->imid_lines > 2 ? parameter_list->imid_lines/2 : 1;

			display_msg[0] = 0x23;
			display_msg[1] = 0x60;
			display_msg[2] = x_mid;
			display_msg[3] = y_mid;
			for(int i=0;i<display_length;i+=1)
				display_msg[i+4] = (uint8_t)state_str[i];

			aibus_handler->writeAIData(&display_msg);
		} else {
			string full_str = state_str;
			if(parameter_list->imid_char >= min_length) {
				const int imid_length = parameter_list->imid_char < 20 ? parameter_list->imid_char : 20;

				for(int i=0;i<imid_length - (state_str.length() + 1 + time_str.length());i+=1)
					full_str += ' ';

				full_str += time_str;
			} else
				full_str = time_str;

			const int display_length = full_str.length() <= parameter_list->imid_char ? full_str.length() : parameter_list->imid_char;
			const unsigned int x_mid = parameter_list->imid_char > display_length ? parameter_list->imid_char/2 - display_length/2 : 0;
			const unsigned int y_mid = parameter_list->imid_lines > 2 ? parameter_list->imid_lines/2 : 1;

			AIData display_msg(4 + display_length, ID_PHONE, ID_IMID_SCR);

			display_msg[0] = 0x23;
			display_msg[1] = 0x60;
			display_msg[2] = x_mid;
			display_msg[3] = y_mid;
			for(int i=0;i<display_length;i+=1)
				display_msg[i+4] = (uint8_t)state_str[i];

			aibus_handler->writeAIData(&display_msg);
		}
	}
}

//Set the IMID phone number.
void CallHandler::setIMIDPhoneNumber(const string number) {
	if(parameter_list->imid_native_phone) {
		AIData number_msg(number.length()+3, ID_PHONE, ID_IMID_SCR);
		number_msg[0] = 0x21;
		number_msg[1] = state == PHONE_STATE_INCOMING ? 0x1 : 0x11;
		number_msg[2] = 0x3;
		for(int i=0;i<number.length();i+=1)
			number_msg[i+3] = uint8_t(number[i]);

		aibus_handler->writeAIData(&number_msg);
	} else if(parameter_list->imid_char > 0 && parameter_list->imid_lines >= 2) {
		const string formatted_number = formatNumberText(number);
		const int min_length = formatted_number.length() <= parameter_list->imid_char ? formatted_number.length() : parameter_list->imid_char;

		const int mid_x = min_length < parameter_list->imid_char ? parameter_list->imid_char/2 - min_length/2 : 0;
		const int mid_y = parameter_list->imid_lines/2 + 1;

		AIData number_msg(min_length + 4, ID_PHONE, ID_IMID_SCR);
		number_msg[0] = 0x23;
		number_msg[1] = 0x60;
		number_msg[2] = mid_x;
		number_msg[3] = mid_y;

		for(int i=0;i<min_length;i+=1)
			number_msg[i+4] = uint8_t(formatted_number[i]);

		aibus_handler->writeAIData(&number_msg);
	}
}

//Clear everything in the phone window.
void CallHandler::clear() {
	for(int i=1;i<6;i+=1)
		text_handler->writePhoneWindowText("", 0, i);
	for(int i=0;i<2;i+=1)
		text_handler->writePhoneWindowText("", 1, i);
	in_call = false;

	createPhoneMenu();
}

//Perform the call end functions on the next loop.
void CallHandler::queueCallEnd() {
	call_end_queued = true;
}

//Set the timer on the next loop.
void CallHandler::queueTimer(const unsigned long time) {
	timer_queued = true;
	queued_time = time;
}

//Get a string describing the call state.
string CallHandler::getStateText() {
	switch(parameter_list->call_state) {
	case PHONE_STATE_ACTIVE:
		return getString(LOCALE_STRING_IN_CALL, parameter_list->locale);
	case PHONE_STATE_DIALING:
		return getString(LOCALE_STRING_DIALING, parameter_list->locale);
	case PHONE_STATE_INCOMING:
		return getString(LOCALE_STRING_INCOMING, parameter_list->locale);
	case PHONE_STATE_HOLD:
		return getString(LOCALE_STRING_HOLD, parameter_list->locale);
	case PHONE_STATE_ALERTING:
		return getString(LOCALE_STRING_ALERTING, parameter_list->locale);
	case PHONE_STATE_DISCONNECTED:
		return getString(LOCALE_STRING_DISCONNECTED, parameter_list->locale);		
	default:
		return "";
	}
}

//Format the number string to match a local standard.
string CallHandler::formatNumberText(const string number) {
	string formatted_number = number;

	bool local = formatted_number.find('+') == string::npos;

	if(!local) {
		while(formatted_number.find('+') != string::npos)
			formatted_number.erase(formatted_number.find('+'), 1);
	}

	bool full_format_found = false;
	for(auto format: formats) {
		if(local) {
			if(parameter_list->country_code.compare(format.country_code) != 0)
				continue;
		} else {
			const string header = formatted_number.substr(0, format.country_code.size());
			if(header.compare(format.country_code) != 0)
				continue;

			if(header.compare(parameter_list->country_code) == 0)
				local = true;
		}

		for(auto number_format: format.formats) {
			bool format_found = false;
			unsigned int country_positions = 0, area_positions = 0, number_positions = 0;
			for(auto c: number_format) {
				switch(c) {
				case 'C': //Country code.
					country_positions += 1;
					break;
				case 'A': //Area code.
					area_positions += 1;
					break;
				case 'N': //Number.
					number_positions += 1;
					break;
				}
			}

			if(formatted_number.size() == country_positions + area_positions + number_positions) { //Full number.
				string new_number = number_format;
				int n=0;
				for(int i=0;i<new_number.size();i+=1) {
					switch(new_number[i]) {
					case 'C':
					case 'A':
					case 'N':
						if(n < formatted_number.size()) {
							new_number[i] = formatted_number[n];
							n += 1;
						}
						break;
					}
				}

				formatted_number = new_number;
				format_found = true;
			} else if(formatted_number.size() == area_positions + number_positions) { //Number with area code.
				string new_number = number_format;
				int n=0;
				for(int i=0;i<new_number.size();i+=1) {
					switch(new_number[i]) {
					case 'A':
					case 'N':
						if(n < formatted_number.size()) {
							new_number[i] = formatted_number[n];
							n += 1;
						}
						break;
					case 'C':
						new_number.erase(i, 1);
						i -= 1;
						break;
					}
				}
				formatted_number = new_number;
				format_found = true;
			} else if(formatted_number.size() == number_positions) { //Number with no area code.
				string new_number = number_format;
				int n=0;
				for(int i=0;i<new_number.size();i+=1) {
					switch(new_number[i]) {
					case 'N':
						if(n < formatted_number.size()) {
							new_number[i] = formatted_number[n];
							n += 1;
						}
						break;
					case 'A':
					case 'C':
						new_number.erase(i, 1);
						i -= 1;
						break;
					}
				}
				formatted_number = new_number;
				format_found = true;
			} else if(formatted_number.size() == number_positions + country_positions) {
				string new_number = number_format;
				int n=0;
				for(int i=0;i<new_number.size();i+=1) {
					switch(new_number[i]) {
					case 'C':
					case 'N':
						if(n < formatted_number.size()) {
							new_number[i] = formatted_number[n];
							n += 1;
						}
						break;
					case 'A':
						new_number.erase(i, 1);
						i -= 1;
						break;
					}
				}
				formatted_number = new_number;
				format_found = true;
			}

			if(format_found) {
				full_format_found = true;
				break;
			}
		}

		if(full_format_found)
			break;
	}

	size_t pos = string::npos;
	while((pos = formatted_number.find('\"')) != string::npos)
		formatted_number.erase(pos, 1);

	while((pos = formatted_number.find("  ")) != string::npos)
		formatted_number.erase(pos, 2);

	while((pos = formatted_number.find("()")) != string::npos)
		formatted_number.erase(pos, 2);

	while((pos = formatted_number.find("- ")) != string::npos)
		formatted_number.erase(pos, 2);

	while((pos = formatted_number.find(" -")) != string::npos)
		formatted_number.erase(pos, 2);

	while((pos = formatted_number.find("(-)")) != string::npos)
		formatted_number.erase(pos, 3);

	while((pos = formatted_number.find("( )")) != string::npos)
		formatted_number.erase(pos, 3);

	for(int i=0;i<formatted_number.size();i+=1) {
		if(formatted_number[i] == ' ') {
			formatted_number.erase(i, 1);
			i -= 1;
		} else
			break;
	}

	if(!full_format_found && !local)
		formatted_number.insert(formatted_number.begin(), '+');

	return formatted_number;
}

//Create the default phone menu.
void CallHandler::createPhoneMenu() {
	for(int i=0;i<5;i+=1)
		text_handler->writeSideMenuText("", i);

	const MenuList side_menu = getMenu(MENU_INDEX_MAIN, parameter_list->locale);

	for(int i=0;i<side_menu.size();i+=1)
		text_handler->writeSideMenuText(side_menu[i], i);

	parameter_list->side_menu = SIDE_MENU_PHONE;
}

//Create the menu for when a call is active.
void CallHandler::createMenuInCall() {
	for(int i=0;i<5;i+=1)
		text_handler->writeSideMenuText("", i);

	const MenuList side_menu = getMenu(MENU_INDEX_MAIN_IN_CALL, parameter_list->locale);

	for(int i=0;i<side_menu.size();i+=1)
		text_handler->writeSideMenuText(side_menu[i], i);

	parameter_list->side_menu = SIDE_MENU_PHONE_IN_CALL;
}

//Create the menu for when a call is active.
void CallHandler::createIncomingCallMenu() {
	for(int i=0;i<5;i+=1)
		text_handler->writeSideMenuText("", i);

	const MenuList side_menu = getMenu(MENU_INDEX_MAIN_INCOMING, parameter_list->locale);

	for(int i=0;i<side_menu.size();i+=1)
		text_handler->writeSideMenuText(side_menu[i], i);

	parameter_list->side_menu = SIDE_MENU_PHONE_INCOMING;
}