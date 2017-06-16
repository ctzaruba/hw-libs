#include "mbed.h"

#include "ByzanceReporter.h"

void ByzanceReporter::report(event_t event){

	// vyrobí JSON s povinnýma labelama
	picojson::object	json_object_outcomming;
	message_struct		msg;

	// in every case change to proper value!!!
	msg.topic.assign("report_out/");

	switch(event){
	case REPORT_EVENT_WELCOME:
		json_object_outcomming["device"] = picojson::value(TOSTRING_TARGET(__BUILD_TARGET__));
		msg.topic += "state";
		break;
	case REPORT_EVENT_BACKUP_START:
		json_object_outcomming["phase"] = picojson::value("start");
		json_object_outcomming["build_id"] = picojson::value(TOSTRING(__BUILD_ID__));
		msg.topic += "backup";
		break;
	case REPORT_EVENT_BACKUP_FINISH:
		json_object_outcomming["phase"] = picojson::value("done");
		json_object_outcomming["build_id"] = picojson::value(TOSTRING(__BUILD_ID__));
		msg.topic += "backup";
		break;
	default:
		return;
	}


	// serializuje a odešle do brokeru
	string str = picojson::value(json_object_outcomming).serialize();
	msg.payload = str;

	ByzanceClient::send_message(DEVTYPE_YODA, &msg);

}
