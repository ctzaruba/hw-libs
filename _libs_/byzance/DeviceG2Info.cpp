#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)

#include "DeviceG2Info.h"

void DeviceG2Info::Parse(char* message){

	ByzanceLogger::log("INFO CALLBACK\n");

	// připraví odchozí json typu objekt
	picojson::object json_outcomming;
	json_outcomming["type"] = picojson::value("response");

	char outcomming_topic_name[MQTT_MAX_TOPIC_SIZE];

	string str = picojson::value(json_outcomming).serialize();
	#if ENABLE_JSON_CONSOLE
		ByzanceLogger::debug("************************************\n");
		ByzanceLogger::debug("* Outcomming JSON:\n");
		for (picojson::object::const_iterator i = json_outcomming.begin(); i != json_outcomming.end(); ++i) {
			ByzanceLogger::debug("* %s - %s\n", i->first.c_str(), i->second.to_str().c_str());
		}
		ByzanceLogger::debug("************************************\n");
	#endif

	sprintf(outcomming_topic_name, "%s/info_out/%s", Byzance::_fullID, "odpoved");

	Byzance::device_outcomming_message(outcomming_topic_name, (char*)str.c_str(), str.length());
}

#endif
