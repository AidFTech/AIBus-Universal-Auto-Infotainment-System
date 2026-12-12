#include "Text_Handler.h"

TextHandler::TextHandler(AIBusHandler* ai_handler, ParameterList* parameter_list) {
	this->ai_handler = ai_handler;
	this->parameter_list = parameter_list;
}

//Clear all text in the audio window.
void TextHandler::clearAllText() {
	clearAllText(false);
}

//Clear all text in the audio window. If refresh is true, send the signal to refresh the screen.
void TextHandler::clearAllText(const bool refresh) {
	uint8_t data[] = {0x20, 0x6F};
	if(refresh)
		data[1] |= 0x10;

	AIData clear_msg(sizeof(data), ID_RADIO, ID_NAV_COMPUTER, data);

	ai_handler->writeAIData(&clear_msg, parameter_list->computer_connected);
	
	this->sendMirrorClearMessage(0xF, false);
}

//Clear all text in the audio window.
void TextHandler::clearNavText(const bool refresh) {
	uint8_t data[] = {0x20, 0x6F};
	if(refresh)
		data[1] |= 0x10;

	AIData clear_msg(sizeof(data), ID_RADIO, ID_NAV_COMPUTER, data);

	ai_handler->writeAIData(&clear_msg, parameter_list->computer_connected);
}

//Clear all text in the audio winodw but the title.
void TextHandler::clearAllSubtext() {
	clearAllSubtext(false);
}

//Clear all text in the audio winodw but the title. If refresh is true, send the signal to refresh the screen.
void TextHandler::clearAllSubtext(const bool refresh) {
	uint8_t data[] = {0x20, 0x6E};
	if(refresh)
		data[1] |= 0x10;

	AIData clear_msg(sizeof(data), ID_RADIO, ID_NAV_COMPUTER, data);

	ai_handler->writeAIData(&clear_msg, parameter_list->computer_connected);
	
	this->sendMirrorClearMessage(0xE, false);
}

//Set a preliminary header.
void TextHandler::setBlankHeader(String header) { 
	AIData header_change(header.length() + 3, ID_RADIO, ID_NAV_COMPUTER);

	header_change.data[0] = 0x23;
	header_change.data[1] = 0x70;
	header_change.data[2] = 0x0;

	for(int i=0;i<header.length();i+=1)
		header_change.data[i+3] = uint8_t(header.charAt(i));

	ai_handler->writeAIData(&header_change, parameter_list->computer_connected);
}

//Send a text control message to recipient, indicating source is in control.
void TextHandler::sendSourceTextControl(const uint8_t recipient, const uint8_t source, bool ack) {
	uint8_t data[] = {0x40, 0x01, source};
	AIData text_control_msg(sizeof(data), ID_RADIO, recipient, data);

	if(recipient == ID_RADIO || recipient == 0 || recipient == 0xFF)
		ack = false;

	ai_handler->writeAIData(&text_control_msg, ack);
}

//Write text to the overlay header in the nav window.
void TextHandler::setOverlayHeader(String text) {
	if(text.length() > 64)
		text = text.substring(0, 64);

	AIData header_msg(2 + text.length(), ID_RADIO, ID_NAV_COMPUTER);
	header_msg.data[0] = 0x22;
	header_msg.data[1] = 0x61;

	for(int i=0;i<text.length();i+=1)
		header_msg.data[i+2] = uint8_t(text.charAt(i));

	ai_handler->writeAIData(&header_msg, parameter_list->computer_connected);
}

//Write the radio header to the screen.
void TextHandler::setRadioHeader(const uint8_t sub_id, const uint8_t preset) {
	String header_text = "";
	switch(sub_id) {
	case SUB_FM1:
		header_text += "FM1";
		break;
	case SUB_FM2:
		header_text += "FM2";
		break;
	case SUB_AM:
		header_text += "AM";
		break;
	}

	if(preset > 0)
		header_text += "-" + String(preset);

	AIData text_msg = getTextMessage(header_text, 0, 0);
	ai_handler->writeAIData(&text_msg, parameter_list->computer_connected);
}

//Write a radio frequency to the screen.
void TextHandler::sendTunedFrequencyMessage(const uint16_t frequency, const bool mhz, const bool sub) {
	sendTunedFrequencyMessage(0, frequency, mhz, sub);
}

//Write a radio frequency to the screen.
void TextHandler::sendTunedFrequencyMessage(const uint8_t preset, const uint16_t frequency, const bool mhz, const bool sub) {
	last_frequency = frequency;
	String frequency_text = "";
	if(mhz) {
		if(frequency%100 >= 10)
			frequency_text = String(frequency/100) + "." + String(frequency%100) + " MHz";
		else
			frequency_text = String(frequency/100) + ".0" + String(frequency%100) + " MHz";
	} else
		frequency_text = String(frequency) + " kHz";
		
	uint8_t group = 0, area = 1;
	if(sub) {
		group = 1;
		area = 2;
	}
		
	AIData frequency_message = getTextMessage(frequency_text, group, area);
	frequency_message.data[1] |= 0x10;
	ai_handler->writeAIData(&frequency_message, parameter_list->computer_connected);

	this->sendIMIDFrequencyMessage(frequency, parameter_list->last_sub, preset);
	this->sendMirrorMessage(frequency_text, 1, true);
}

//Write an FM Stereo indicator to the screen.
void TextHandler::sendStereoMessage(const bool stereo) {
	if(stereo) {
		AIData stereo_message = getTextMessage("St", 0x1, 0);
		stereo_message.data[1] |= 0x10;
		ai_handler->writeAIData(&stereo_message, parameter_list->computer_connected);
		this->sendMirrorMessage("St", 4, false);
	} else {
		uint8_t data[] = {0x20, 0x71, 0x0};
		AIData stereo_message(sizeof(data), ID_RADIO, ID_NAV_COMPUTER, data);
		
		ai_handler->writeAIData(&stereo_message, parameter_list->computer_connected);

		this->sendMirrorMessage("", 4, false);
	}
	this->sendIMIDFrequencyMessage(last_frequency, parameter_list->last_sub, parameter_list->current_preset);
}

//Send the short 8-character RDS message to the screen.
void TextHandler::sendShortRDSMessage(String text) {
	if(text.length() > 0) {
		for(int i=0;i<text.length();i+=1) {
			if(text.charAt(i) < 0x20)
				text.setCharAt(i, ' ');
		}

		AIData rds_message = getTextMessage(text, 0, 1);
		rds_message.data[1] |= 0x10;
		ai_handler->writeAIData(&rds_message, parameter_list->computer_connected);
	} else {
		uint8_t data[] = {0x20, 0x70, 0x1};
		AIData clear_message(sizeof(data), ID_RADIO, ID_NAV_COMPUTER, data);

		ai_handler->writeAIData(&clear_message, parameter_list->computer_connected);
	}
}

//Send the full RDS message to the screen.
void TextHandler::sendLongRDSMessage(String text) {
	if(text.length() > 0) {
		text = trimText(text);

		if(text.length() <= 0)
			return;

		String sub_text[] = {"","","","",""};
		
		splitText((parameter_list->screen_w/2)/28, text, sub_text, sizeof(sub_text)/sizeof(String));
		
		for(int i=0;i<sizeof(sub_text)/sizeof(String);i+=1) {
			AIData rds_message;
			if(sub_text[i].length() > 0) {
				rds_message = getTextMessage(sub_text[i], 0, uint8_t(i+1));
			} else {
				uint8_t clear_data[] = {0x20, 0x60, uint8_t(i+1)};
				rds_message.refreshAIData(sizeof(clear_data), ID_RADIO, ID_NAV_COMPUTER);
				rds_message.refreshAIData(clear_data);
			}
			
			if(i >= 4 && rds_message.l>=2)
				rds_message.data[1] |= 0x10;
			
			if(!ai_handler->writeAIData(&rds_message, parameter_list->computer_connected))
				parameter_list->computer_connected = false;
		}

		if(parameter_list->header_rds_setting == HEADER_RDS_ALWAYS || (parameter_list->info_mode && parameter_list->header_rds_setting == HEADER_RDS_INFO_MODE)) {
			text.replace("#", "##  ");
			text.trim();
			setOverlayHeader(text);
		}
	} else {
		for(int i=0;i<5;i+=1) {
			uint8_t clear_data[] = {0x20, 0x60, uint8_t(i+1)};
			if(i >= 4)
				clear_data[1] |= 0x10;

			AIData clear_msg(sizeof(clear_data), ID_RADIO, ID_NAV_COMPUTER, clear_data);

			if(!ai_handler->writeAIData(&clear_msg, parameter_list->computer_connected))
				parameter_list->computer_connected = false;
		}
	}
}

//Create a placeholder window for a phone call.
void TextHandler::createPhoneWindow() {
	const MenuList phone_menu = getMenu(MENU_INDEX_RADIO_PHONE_MENU, parameter_list->locale);

	clearAllText();
	AIData phone_header = getTextMessage(phone_menu.title, 0x0, 0x0);
	AIData phone_option = getTextMessage(phone_menu.getLocalEntry(MENU_INDEX_RADIO_PHONE_MENU_PHONE_MENU), 0xB, 0x0);
	AIData end_option = getTextMessage(phone_menu.getLocalEntry(MENU_INDEX_RADIO_PHONE_MENU_END), 0xB, 0x1);
	
	end_option.data[1] |= 0x10;
	
	ai_handler->writeAIData(&phone_header, parameter_list->computer_connected);
	ai_handler->writeAIData(&phone_option, parameter_list->computer_connected);
	ai_handler->writeAIData(&end_option, parameter_list->computer_connected);

	uint8_t phone_allow_data[] = {0x40, 0x1, 0xC8};
	AIData phone_allow_msg(sizeof(phone_allow_data), ID_RADIO, ID_NAV_COMPUTER, phone_allow_data);
	ai_handler->writeAIData(&phone_allow_msg, parameter_list->computer_connected);
}

//Write the radio-handling menu to screen.
void TextHandler::createRadioMenu(const uint8_t sub) {
	if(sub != SUB_AM && sub != SUB_FM1 && sub != SUB_FM2)
		return;

	MenuList radio_menu = getMenu(MENU_INDEX_RADIO_MAIN_MENU, 0);

	String manual_tune_msg;
	if(parameter_list->manual_tune_mode)
		manual_tune_msg = String("< ") + radio_menu.getLocalEntry(MENU_INDEX_RADIO_MAIN_MENU_MANUAL) + String(" >");
	else
		manual_tune_msg = radio_menu.getLocalEntry(MENU_INDEX_RADIO_MAIN_MENU_MANUAL);

	String preset_msg = radio_menu.getLocalEntry(MENU_INDEX_RADIO_MAIN_MENU_PRESETS);
	AIData manual_tune_aid = getTextMessage(manual_tune_msg, 0xB, 0);
	ai_handler->writeAIData(&manual_tune_aid, parameter_list->computer_connected);

	AIData preset_aid = getTextMessage(preset_msg, 0xB, 1);
	if(sub == SUB_AM)
		preset_aid.data[1] |= 0x10;

	ai_handler->writeAIData(&preset_aid, parameter_list->computer_connected);

	if(sub != SUB_AM) {
		String scan_msg = String(parameter_list->scan_on ? "#RON " : "#ROF ") + radio_menu.getLocalEntry(MENU_INDEX_RADIO_MAIN_MENU_SCAN), list_msg = radio_menu.getLocalEntry(MENU_INDEX_RADIO_MAIN_MENU_STATION_LIST);
		
		AIData scan_aid = getTextMessage(scan_msg, 0xB, 2, false);
		ai_handler->writeAIData(&scan_aid, parameter_list->computer_connected);

		AIData list_aid = getTextMessage(list_msg, 0xB, 3);
		list_aid.data[1] |= 0x10;
		ai_handler->writeAIData(&list_aid, parameter_list->computer_connected);
	}
}

//Send the IMID source control message.
void TextHandler::sendIMIDSourceMessage(const uint8_t source, const uint8_t subsource) {
	if(!parameter_list->imid_connected)
		return;
	
	uint8_t function_data[] = {0x40, 0x10, source, subsource};
	AIData function_msg(sizeof(function_data), ID_RADIO, ID_IMID_SCR, function_data);

	ai_handler->writeAIData(&function_msg);
}

//Send the frequency message to the IMID.
void TextHandler::sendIMIDFrequencyMessage(const uint16_t frequency, const uint8_t subsrc, const uint8_t preset) {
	if(!parameter_list->imid_connected || parameter_list->info_mode || subsrc > SUB_AM)
		return;

	if(parameter_list->imid_radio) {
		uint8_t dec = 2, freq_letter = 0x4D;
		if(subsrc == SUB_AM) {
			dec = 0;
			freq_letter = 0x6B;
		}

		uint8_t freq_data[] = {0x67, uint8_t((frequency&0xFF00)>>8), uint8_t(frequency&0xFF), dec, 0, freq_letter};
		if(parameter_list->fm_stereo)
			freq_data[4] |= 0x10;

		if(preset > 0)
			freq_data[4] |= (preset&0xF);

		AIData freq_msg(sizeof(freq_data), ID_RADIO, ID_IMID_SCR, freq_data);

		ai_handler->writeAIData(&freq_msg);
	} else if(parameter_list->imid_lines > 0 && parameter_list->imid_char > 0) {
		const uint8_t line = (parameter_list->imid_lines+1)/2;
		
		String freq_text = "";
		if(parameter_list->imid_char >= 15) {
			if(subsrc == SUB_FM1)
				freq_text = "FM1";
			else if(subsrc == SUB_FM2)
				freq_text = "FM2";
			else if(subsrc == SUB_AM)
				freq_text = "AM";

			if(preset > 0)
				freq_text += "-" + String(preset) + " ";
			else
				freq_text += "   ";
		} else {
			if(preset > 0)
				freq_text += String(preset) + " ";
			else
				freq_text += "  ";

			if(frequency < 10000)
				freq_text += " ";
		}
			
		if(subsrc != SUB_AM) {
			if(frequency%100 >= 10)
				freq_text += String(frequency/100) + "." + String(frequency%100);
			else
				freq_text += String(frequency/100) + ".0" + String(frequency%100);

			if(parameter_list->imid_char >= 15)
				freq_text += "MHz";
		} else {
			freq_text += String(frequency);

			if(parameter_list->imid_char >= 15)
				freq_text += "kHz";
		}

		if(freq_text.length() + 4 < parameter_list->imid_char) {
			if(parameter_list->fm_stereo)
				freq_text += " St.";
			else
				freq_text += "    ";
		}
		
		int16_t imid_char = parameter_list->imid_char/2 - freq_text.length()/2;
		if(imid_char < 0)
			imid_char = 0;
		
		AIData freq_msg(freq_text.length() + 4, ID_RADIO, ID_IMID_SCR);
		freq_msg.data[0] = 0x23;
		freq_msg.data[1] = 0x60;
		freq_msg.data[2] = imid_char&0xFF;
		freq_msg.data[3] = line;
		for(int i=0;i<freq_text.length();i+=1)
			freq_msg.data[i+4] = uint8_t(freq_text.charAt(i));
		
		ai_handler->writeAIData(&freq_msg);
	}
}

//Send an RDS message to the IMID. This is not the message that is displayed when Info is pressed.
void TextHandler::sendIMIDRDSMessage(String text) {
	sendIMIDRDSMessage(last_frequency, text);
}

//Send an RDS message to the IMID. This is not the message that is displayed when Info is pressed.
void TextHandler::sendIMIDRDSMessage(const uint16_t frequency, String text) {
	if(!parameter_list->imid_connected || parameter_list->info_mode)
		return;

	//if(text.length() <= 0)
	//	text = " ";

	if(parameter_list->imid_radio) {
		AIData rds_msg(2 + text.length(), ID_RADIO, ID_IMID_SCR);

		rds_msg[0] = 0x63;
		rds_msg[1] = 0x61;

		for(int i=0;i<text.length() && i<rds_msg.l;i+=1)
			rds_msg[i+2] = uint8_t(text.charAt(i));

		ai_handler->writeAIData(&rds_msg);
	} else if(parameter_list->imid_lines >= 2 && parameter_list->imid_char > 0) {
		const uint8_t line = (parameter_list->imid_lines+1)/2 + 1;

		int16_t imid_char = parameter_list->imid_char/2 - text.length()/2;
		if(imid_char < 0)
			imid_char = 0;

		AIData rds_msg(text.length() + 4, ID_RADIO, ID_IMID_SCR);
		rds_msg.data[0] = 0x23;
		rds_msg.data[1] = 0x60;
		rds_msg.data[2] = imid_char&0xFF;
		rds_msg.data[3] = line;
		for(int i=0;i<text.length();i+=1)
			rds_msg.data[i+4] = uint8_t(text.charAt(i));

		ai_handler->writeAIData(&rds_msg);
	}
}

//Send the full RDS message to a radio-supporting IMID.
void TextHandler::sendIMIDFullRDSMessage(String text) {
	if(!parameter_list->imid_connected || !parameter_list->imid_radio)
		return;

	AIData rds_msg(2 + text.length(), ID_RADIO, ID_IMID_SCR);

	rds_msg[0] = 0x63;
	rds_msg[1] = 0x62;

	for(int i=0;i<text.length() && i<rds_msg.l;i+=1)
		rds_msg[i+2] = uint8_t(text.charAt(i));

	ai_handler->writeAIData(&rds_msg);
}

//Send an info message.
void TextHandler::sendIMIDInfoMessage(String text) {
	if(!parameter_list->info_mode)
		return;

	if(parameter_list->imid_char <= 0 || parameter_list->imid_lines <= 0)
		return;

	const uint8_t line = (parameter_list->imid_lines+1)/2;
	text = text.substring(0, parameter_list->imid_char);

	AIData info_msg(text.length() + 4, ID_RADIO, ID_IMID_SCR);
	info_msg.data[0] = 0x23;
	info_msg.data[1] = 0x60;
	if(parameter_list->imid_char >= 16)
		info_msg.data[2] = parameter_list->imid_char/2 - text.length()/2;
	else
		info_msg.data[2] = 0;
	info_msg.data[3] = line;
	for(int i=0;i<text.length();i+=1)
		info_msg.data[i+4] = uint8_t(text.charAt(i));

	ai_handler->writeAIData(&info_msg);
}

//Send a callsign message to the IMID.
void TextHandler::sendIMIDCallsignMessage(String text) {
	if(!parameter_list->imid_connected || parameter_list->info_mode)
		return;
	
	if(parameter_list->imid_radio) {
		AIData cs_msg(2 + text.length(), ID_RADIO, ID_IMID_SCR);

		cs_msg.data[0] = 0x63;
		cs_msg.data[1] = 0x60;

		for(int i=0;i<text.length();i+=1)
			cs_msg.data[i+2] = uint8_t(text.charAt(i));

		ai_handler->writeAIData(&cs_msg);
	} 
}

//Send a "clear" message to the mirror.
void TextHandler::sendMirrorClearMessage(const uint8_t index, const bool refresh) {
	if(!parameter_list->mirror_connected)
		return;
	
	uint8_t mirror_data[] = {0x20, uint8_t(0x60|(index&0xF))};

	if(refresh)
		mirror_data[1] |= 0x10;

	AIData mirror_msg(sizeof(mirror_data), ID_RADIO, ID_ANDROID_AUTO, mirror_data);
	parameter_list->mirror_connected = ai_handler->writeAIData(&mirror_msg, parameter_list->mirror_connected);
}

//Send a text message to the mirror.
void TextHandler::sendMirrorMessage(String text, const uint8_t index, const bool refresh) {
	if(!parameter_list->mirror_connected)
		return;

	uint8_t mirror_data[2 + text.length()];
	mirror_data[0] = 0x23;
	mirror_data[1] = 0x60|(index&0xF);

	if(refresh)
		mirror_data[1] |= 0x10;

	for(int i=0;i<text.length();i+=1)
		mirror_data[i+2] = uint8_t(text.charAt(i));

	AIData mirror_msg(sizeof(mirror_data), ID_RADIO, ID_ANDROID_AUTO, mirror_data);

	parameter_list->mirror_connected = ai_handler->writeAIData(&mirror_msg, parameter_list->mirror_connected);
}

//Send the time message.
void TextHandler::sendTime() {
	if(!parameter_list->send_time)
		return;
	
	int16_t full_minute = parameter_list->hour*60 + parameter_list->min + parameter_list->offset*30;
						
	/*while(hour < 0)
		hour += 24;
	while(hour > 23)
		hour -= 24;
	
	while(minute < 0)
		minute += 60;
	while(minute > 59)
		minute -= 60;*/
	
	while(full_minute >= 1440)
		full_minute -= 1440;
	while(full_minute < 0)
		full_minute += 1440;

	int8_t hour = full_minute/60;
	if(parameter_list->send_12h)
		hour |= 0x80;
	if(parameter_list->auto_clock)
		hour |= 0x40;

	const int8_t minute = full_minute%60;

	uint8_t clock_data[] = {0xA1, 0x1F, 0x1, uint8_t(hour), uint8_t(minute), uint8_t(parameter_list->minute_timer/1000)};
	AIData clock_msg(sizeof(clock_data), ID_RADIO, 0xFF, clock_data);
	
	ai_handler->writeAIData(&clock_msg, false);
}

//Get a text message from a string.
AIData getTextMessage(String text, const uint8_t group, const uint8_t area, const bool replace_number_signs) {
	if(replace_number_signs)
		text.replace("#","##  ");
	
	uint8_t text_data[3 + text.length()];
	text_data[0] = 0x23;
	text_data[1] = 0x60 | (group&0xF);
	text_data[2] = area;
	
	for(int i=0;i<text.length();i+=1)
		text_data[i+3] = uint8_t(text.charAt(i));
	
	AIData text_message(sizeof(text_data), ID_RADIO, ID_NAV_COMPUTER, text_data);
	
	return text_message;
	
}

//Trim non-printing characters from a string.
String trimText(String text) {
	for(int c=0;c<text.length();c+=1) {
		if(text.charAt(c) < ' ') {
			return text.substring(0,c);
		}
	}
	return text;
}