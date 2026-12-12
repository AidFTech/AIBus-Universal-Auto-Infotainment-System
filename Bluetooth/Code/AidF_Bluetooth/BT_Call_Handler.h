#include <vector>

#include "Parameter_List.h"
#include "Text_Handler.h"
#include "Ini_Context.h"

#include "AIBus/Client_AIBus_Handler.h"
#include "Number_Format/Number_Format.h"

#ifndef call_handler_h
#define call_handler_h

//AIBus proxy for calls.
class CallHandler {
public:
	CallHandler(ClientAIBusHandler* aibus_handler, ParameterList* parameter_list, TextHandler* text_handler);
	void loop();

	void setTimer(const unsigned long time);
	void setPhoneNumber(const string number);

	void clear();
	void queueCallEnd();
	void queueTimer(const unsigned long time);
private:
	ClientAIBusHandler* aibus_handler;
	TextHandler* text_handler;
	ParameterList* parameter_list;

	vector<NumberFormat> formats;

	bool in_call = false;
	bta_phone_state state = PHONE_STATE_DISCONNECTED;

	bool call_end_queued = false;

	bool timer_queued = false;
	unsigned long queued_time = 0;

	string getStateText();
	string formatNumberText(const string number);

	void setIMIDTimer(const unsigned long time);
	void setIMIDPhoneNumber(const string number);

	void createPhoneMenu();
	void createMenuInCall();
	void createIncomingCallMenu();
};

#endif