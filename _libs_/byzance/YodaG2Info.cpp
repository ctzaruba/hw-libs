#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2Info.h"

void YodaG2Info::Parse(MQTT::MessageData& md){

	// připraví odchozí json typu objekt
	picojson::object json_outcomming;
	json_outcomming["type"] = picojson::value("response");

	ByzanceLogger::debug("INFO CALLBACK\n");

	/*
	 * Convert topic name and message payload to the string
	 */
	string incomming_topic_name	((char*) md.topicName.lenstring.data, 	md.topicName.lenstring.len);
	string incomming_payload	((char*) md.message.payload, 			md.message.payloadlen);

	char outcomming_topic_name[MQTT_MAX_TOPIC_SIZE];

	/*
	 * Rozparsuje JSON a zjistí, jestli je validní
	 */
	picojson::value json_incomming;
	const char * s = incomming_payload.c_str();
	string err = picojson::parse(json_incomming, s, s + strlen(s));

	// there is no error while parsing JSON
	if(err.empty()){

		// zkontroluje, jesti je JSON object
		if (json_incomming.is<picojson::object>()) {

			// přečte json object a vypíše do konzole
			// todo: odstranit
			const picojson::object& o = json_incomming.get<picojson::object>();
			for (picojson::object::const_iterator i = o.begin(); i != o.end(); ++i) {
				ByzanceLogger::debug("   data: %s - %s\n", i->first.c_str(), i->second.to_str().c_str());
			}

			if(json_incomming.contains("messageId")){
				goto logic;
			} else {
				// incomming json doesn't contain label messageId
				ByzanceLogger::debug("*** ERROR: missing messageId\n");
				json_outcomming["status"] = picojson::value("error");
				json_outcomming["error"] = picojson::value("missing label messageId");
			}

		} else {
			// incomming json isn't object
			json_outcomming["status"] = picojson::value("error");
			json_outcomming["error"] = picojson::value("json is't object");
		}

	} else {
		// incomming json isn't valid
		ByzanceLogger::debug("*** ERROR: invalid JSON\n");
		json_outcomming["status"] = picojson::value("error");
		json_outcomming["error"] = picojson::value("invalid JSON");
	}

	logic:

	/*
	 * odsud mám ověřeno, je je příchozí JSON validní, je typu objekt a obsahuje messageId
	 */

	// vložím od ochozího jsonu stejný messageId, jako je příchozí
	json_outcomming["messageId"] = picojson::value(json_incomming.get("messageId").get<string>().c_str());

	int res;

	char subtopic2[100];

	// načte druhý level topicu do proměnné subtopic2
	res = get_subtopic((char*)incomming_topic_name.c_str(), subtopic2, 2);

	if (strcmp("firmware", subtopic2) == 0) {
		json_outcomming["status"] = picojson::value("ok");
		json_outcomming["version_core"] = picojson::value("some value");
		json_outcomming["version_lib"] = picojson::value("some value");
		json_outcomming["version_mbed"] = picojson::value("some value");
		json_outcomming["build_id"] = picojson::value("some value");
		json_outcomming["build_datetime"] = picojson::value("some value");

	} else if (strcmp("bootloader", subtopic2) == 0) {
		json_outcomming["status"] = picojson::value("ok");
		json_outcomming["version_core"] = picojson::value("some value");
		json_outcomming["version_mbed"] = picojson::value("some value");
		json_outcomming["build_id"] = picojson::value("some value");
		json_outcomming["build_datetime"] = picojson::value("some value");

	} else if (strcmp("datetime", subtopic2) == 0) {
		json_outcomming["status"] = picojson::value("ok");
		json_outcomming["datetime"] = picojson::value("some value");

	} else if (strcmp("device_counter", subtopic2) == 0) {
		json_outcomming["status"] = picojson::value("ok");
		json_outcomming["device_counter"] = picojson::value("some value");

	} else if (strcmp("autobackup", subtopic2) == 0) {
		uint32_t autobackup;

		Byzance::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &autobackup, EXTMEM_SIZEOF_AUTOBACKUP);

		json_outcomming["status"] = picojson::value("ok");
		if(autobackup){
			json_outcomming["autobackup"] = picojson::value("on");
		} else {
			json_outcomming["autobackup"] = picojson::value("off");
		}

	} else if (strcmp("state", subtopic2) == 0) {
		json_outcomming["status"] = picojson::value("ok");
		json_outcomming["state"] = picojson::value("ok");

	} else {
		// unknown subtopic
		ByzanceLogger::debug("*** ERROR: unknown subtopic\n");
		json_outcomming["status"] = picojson::value("error");
		json_outcomming["error"] = picojson::value("unknown subtopic");
	}

	string str = picojson::value(json_outcomming).serialize();
	ByzanceLogger::debug("serialized content = %s\r\n" , str.c_str());

	sprintf(outcomming_topic_name, "yoda_%s/info_out/%s", Byzance::_fullID, subtopic2);
	Byzance::_client->publish(outcomming_topic_name, (char*)str.c_str(), str.length(), MQTT::QOS1);
	return;

}

#endif
