#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2Settings.h"

void YodaG2Settings::Parse(MQTT::MessageData& md){

	// připraví odchozí json typu objekt
	picojson::object json_outcomming;
	json_outcomming["type"] = picojson::value("response");

	ByzanceLogger::debug("SETTINGS CALLBACK\n");
  
	string incomming_topic_name	((char*) md.topicName.lenstring.data, 	md.topicName.lenstring.len);
	string incomming_payload	((char*) md.message.payload, 			md.message.payloadlen);

    char outcomming_topic_name[MQTT_MAX_TOPIC_SIZE];

	/*****************************************************
	 *****************************************************
	 ******
	 ******     PARSE INCOMMING JSON
	 ******
	 *****************************************************
	 *****************************************************/
    picojson::value json_incomming;
    const char * s = incomming_payload.c_str();
    string err = picojson::parse(json_incomming, s, s + strlen(s));

    // there is no error while parsing JSON
    if(err.empty()){

    	// zkontroluje, jesti je JSON object
		if (json_incomming.is<picojson::object>()) {

#if ENABLE_JSON_CONSOLE
			// přečte json object a vypíše do konzole
			ByzanceLogger::debug("************************************\n");
			ByzanceLogger::debug("* Incomming JSON:\n");
			const picojson::object& o = json_incomming.get<picojson::object>();
			for (picojson::object::const_iterator i = o.begin(); i != o.end(); ++i) {
				ByzanceLogger::debug("* %s - %s\n", i->first.c_str(), i->second.to_str().c_str());
			}
			ByzanceLogger::debug("************************************\n");
#endif

			if(json_incomming.contains("messageId") && (json_incomming.contains("value"))){
				goto logic;
			} else {
				// incomming json doesn't contain label messageId
				ByzanceLogger::debug("*** ERROR: missing messageId\n");
				json_outcomming["status"] = picojson::value("error");
				json_outcomming["error"] = picojson::value("missing label messageId or value");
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

	/*****************************************************
	 *
	 *     TOPIC DATETIME
	 *
	 *****************************************************/
	if (strcmp("datetime", subtopic2) == 0) {

		ByzanceLogger::log("matched topic settings/datetime\n");

		time_t timestamp;
		timestamp = (uint32_t)(round(json_incomming.get("value").get<double>()));
		set_time(timestamp);
		ByzanceLogger::log("Setting time to %u\n",(unsigned int)timestamp);

		json_outcomming["status"] = picojson::value("ok");
		// label "value" is copied to response
		json_outcomming["value"] = picojson::value(json_incomming.get("value").get<double>());

	/*****************************************************
	 *
	 *     TOPIC AUTOBACKUP
	 *
	 *****************************************************/
	} else if (strcmp("autobackup", subtopic2) == 0) {

		ByzanceLogger::log("matched topic settings/autobackup\n");

		uint32_t autobackup;

		// autobackup on
		if(json_incomming.get("value").get<bool>()){
			autobackup = 1;

			ByzanceLogger::log("Setting autobackup to 'true'\n");

			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &autobackup, EXTMEM_SIZEOF_AUTOBACKUP);
			json_outcomming["value"] = picojson::value(true);
			json_outcomming["status"] = picojson::value("ok");

		// autobackup on
		} else {
			autobackup = 0;

			ByzanceLogger::log("Setting autobackup to 'false'\n");

			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &autobackup, EXTMEM_SIZEOF_AUTOBACKUP);
			json_outcomming["value"] = picojson::value(false);
			json_outcomming["status"] = picojson::value("ok");
		}

	/*****************************************************
	 *
	 *     TOPIC MQTT_DEBUG
	 *
	 *****************************************************/
	} else if (strcmp("mqtt_debug", subtopic2) == 0) {

		ByzanceLogger::log("matched topic settings/mqtt_debug\n");

		uint32_t mqtt_debug;

		// mqtt debug on
		if(json_incomming.get("value").get<bool>()){
			mqtt_debug = 1;

			ByzanceLogger::log("Setting mqtt_debug to 'true'\n");

			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_DEBUG, &mqtt_debug, EXTMEM_SIZEOF_MQTT_DEBUG);
			json_outcomming["value"] = picojson::value(true);
			json_outcomming["status"] = picojson::value("ok");

		// mqtt debug off
		} else {
			mqtt_debug = 0;

			ByzanceLogger::log("Setting mqtt_debug to 'false'\n");

			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_DEBUG, &mqtt_debug, EXTMEM_SIZEOF_MQTT_DEBUG);
			json_outcomming["value"] = picojson::value(false);
			json_outcomming["status"] = picojson::value("ok");
		}

	/*****************************************************
	 *
	 *     TOPIC MQTT_DEBUG_LEVEL
	 *
	 *****************************************************/
	} else if (strcmp("mqtt_debug_level", subtopic2) == 0) {

		ByzanceLogger::log("matched topic settings/mqtt_debug_level\n");

		uint32_t mqtt_debug_level;
		mqtt_debug_level = (uint32_t)round(json_incomming.get("value").get<double>());

		ByzanceLogger::log("Setting mqtt_debug_level to %d\n", (int)mqtt_debug_level);

		Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_DEBUG, &mqtt_debug_level, EXTMEM_SIZEOF_MQTT_DEBUG);

		json_outcomming["status"] = picojson::value("ok");
		json_outcomming["value"] = picojson::value((double)mqtt_debug_level);

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {

		// unknown subtopic
    	ByzanceLogger::error("*** ERROR: unknown subtopic\n");
    	json_outcomming["status"] = picojson::value("error");
    	json_outcomming["error"] = picojson::value("unknown subtopic");
	}

	/*****************************************************
	 *****************************************************
	 ******
	 ******     SERIALIZE OUTCOMMING RESPONSE
	 ******
	 *****************************************************
	 *****************************************************/
	string str = picojson::value(json_outcomming).serialize();

#if ENABLE_JSON_CONSOLE
	ByzanceLogger::debug("************************************\n");
	ByzanceLogger::debug("* Outcomming JSON:\n");
	for (picojson::object::const_iterator i = json_outcomming.begin(); i != json_outcomming.end(); ++i) {
		ByzanceLogger::debug("* %s - %s\n", i->first.c_str(), i->second.to_str().c_str());
	}
	ByzanceLogger::debug("************************************\n");
#endif

	sprintf(outcomming_topic_name, "yoda_%s/settings_out/whatever", Byzance::_fullID);
	Byzance::_client->publish(outcomming_topic_name, (char*)str.c_str(), str.length(), MQTT::QOS1);

}

#endif
