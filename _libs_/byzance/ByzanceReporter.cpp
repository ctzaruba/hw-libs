#include "mbed.h"

#include "ByzanceReporter.h"

void ByzanceReporter::report(event_t event){

	// vyrobí JSON s povinnýma labelama
	picojson::object	json_object_outcomming;
	message_struct		msg;

	switch(event){
	case REPORT_EVENT_WELCOME:
		// do some magic
	default:
		return;
	}


	// serializuje a odešle do brokeru
	string str = picojson::value(json_object_outcomming).serialize();
	msg.payload = str;

	ByzanceClient::send_message(DEVTYPE_YODA, &msg);

}
