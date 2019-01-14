#include "ByzanceReporter.h"

REGISTER_DEBUG(Reporter);

void ByzanceReporter::report(event_t event, uint32_t confighash, bool restored, struct_resetsource* src, uint32_t cnt){

	// vyrobí JSON s povinnýma labelama
	picojson::object	json_object_outcomming;
	struct_message		msg;

	// in every case change to proper value!!!
	msg.topic.assign("report_out/");

	switch(event){
	case REPORT_EVENT_WELCOME:
	{
		json_object_outcomming["device"]				= picojson::value(TOSTRING_TARGET(__BUILD_TARGET__));
		json_object_outcomming["confighash"]			= picojson::value((double)confighash);
		json_object_outcomming["restored"]				= picojson::value((bool)restored);
		json_object_outcomming["connected_counter"]		= picojson::value((double)cnt);

		picojson::array rstlist;

		if(src->lpwr){
			rstlist.push_back(picojson::value((char*)"LPWR"));
		}

		if(src->wwdg){
			rstlist.push_back(picojson::value((char*)"WWDG"));
		}

		if(src->iwdg){
			rstlist.push_back(picojson::value((char*)"IWDG"));
		}

		if(src->sft){
			rstlist.push_back(picojson::value((char*)"SFT"));
		}

		if(src->por){
			rstlist.push_back(picojson::value((char*)"POR"));
		}

		if(src->pin){
			rstlist.push_back(picojson::value((char*)"PIN"));
		}

		if(src->bor){
			rstlist.push_back(picojson::value((char*)"BOR"));
		}

		json_object_outcomming["reset_source"]	= picojson::value(rstlist);

		msg.topic += "connected";
		break;
	}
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

	/*
	static bin_component_t	comp_previous;
	static char				state_previous[16];

	__TRACE("report: comp = %d, comp_previous = %d\n", comp, comp_previous);
	__TRACE("report: state = %s, state_previous = %s\n", state, state_previous);

	if((comp_previous==comp) && !strcmp(state_previous, state)){
		__DEBUG("duplicity detected\n");
		return;
	}
	*/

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

	/*
	comp_previous = comp;
	strcpy(state_previous, state);
	*/

}
