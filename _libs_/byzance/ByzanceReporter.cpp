#include "ByzanceReporter.h"

REGISTER_DEBUG(Reporter);

void ByzanceReporter::report(event_t event, uint32_t confighash, bool restored){

	// vyrobí JSON s povinnýma labelama
	picojson::object	json_object_outcomming;
	struct_message		msg;

	// in every case change to proper value!!!
	msg.topic.assign("report_out/");

	switch(event){
	case REPORT_EVENT_WELCOME:
		json_object_outcomming["device"]		= picojson::value(TOSTRING_TARGET(__BUILD_TARGET__));
		json_object_outcomming["confighash"]	= picojson::value((double)confighash);
		json_object_outcomming["restored"]		= picojson::value((bool)restored);
		msg.topic += "connected";
		break;
	default:
		return;
	}

	// serializuje a odešle do brokeru
	string str = picojson::value(json_object_outcomming).serialize();
	msg.payload = str;

	ByzanceClient::send_message(&msg);

}

void ByzanceReporter::report_state(bin_component_t comp, char* state){

	// vyrobí JSON s povinnýma labelama
	picojson::object	json_object_outcomming;
	struct_message		msg;

	// in every case change to proper value!!!
	msg.topic.assign("report_out/state");

	// create json
	switch(comp){
	case BIN_COMPONENT_BOOTLOADER:
		json_object_outcomming["bootloader"] = picojson::value(state);
		break;
	case BIN_COMPONENT_FIRMWARE:
		json_object_outcomming["firmware"] = picojson::value(state);
		break;
	case BIN_COMPONENT_BACKUP:
		json_object_outcomming["backup"] = picojson::value(state);
		break;
	case BIN_COMPONENT_BUFFER:
		json_object_outcomming["buffer"] = picojson::value(state);
		break;
	}

	// serializuje a odešle do brokeru
	string str = picojson::value(json_object_outcomming).serialize();
	msg.payload = str;

	ByzanceClient::send_message(&msg);

}
