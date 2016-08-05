#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2Settings.h"

void YodaG2Settings::Parse(MQTT::MessageData& md){

	// připraví odchozí json typu objekt
	picojson::object json_outcomming;
	json_outcomming["type"] = picojson::value("response");

	ByzanceLogger::debug("SETTINGS CALLBACK\n");
  
	//MQTT::Message &message = md.message;

	// příchozí data si převedu na stringy
	//char incomming_topic_name[md.topicName.lenstring.len]	= (char*) md.topicName.lenstring.data;
	//char payload[md.message.payloadlen]						= (char*) md.message.payload;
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

	if (strcmp("datetime", subtopic2) == 0) {
		json_outcomming["status"] = picojson::value("ok");
		// label "value" is copied to response
		json_outcomming["value"] = picojson::value(json_incomming.get("value").get<string>().c_str());

	} else if (strcmp("autobackup", subtopic2) == 0) {

		// autobackup off
		if(strcmp(json_incomming.get("value").get<string>().c_str(), "off")==0){
			// label "value" is copied to response
			json_outcomming["value"] = picojson::value(json_incomming.get("value").get<string>().c_str());
			json_outcomming["status"] = picojson::value("ok");

		// autobackup on
		} else if (strcmp(json_incomming.get("value").get<string>().c_str(), "off")==0){
			// label "value" is copied to response
			json_outcomming["value"] = picojson::value(json_incomming.get("value").get<string>().c_str());
			json_outcomming["status"] = picojson::value("ok");

		// invalid value
		} else {
			json_outcomming["status"] = picojson::value("error");
			json_outcomming["message"] = picojson::value("invalid value");
		}

	} else {

		// unknown subtopic
    	ByzanceLogger::debug("*** ERROR: unknown subtopic\n");
    	json_outcomming["status"] = picojson::value("error");
    	json_outcomming["error"] = picojson::value("unknown subtopic");
	}

	string str = picojson::value(json_outcomming).serialize();
	ByzanceLogger::debug("serialized content = %s\r\n" , str.c_str());
	sprintf(outcomming_topic_name, "yoda_%s/config_out/whatever", Byzance::_fullID);
	Byzance::_client->publish(outcomming_topic_name, (char*)str.c_str(), str.length(), MQTT::QOS1);
	return;

	/*
	// defaultní odchozí payload je příchozí payload
	strncpy(response_payload, incomming_payload.c_str(), incomming_payload.length());
	response_payload[incomming_payload.length()] = '\0'; // terminacni nula, bez ni to samozrejme nefunguje

	char subtopic2[100];
	char subtopic3[100];

	uint32_t tmp32 = 0;
	int res;

	// načte druhý a třetí level topicu do proměnné
	res = get_subtopic(incomming_topic_name, subtopic2, 2);
	res = get_subtopic(incomming_topic_name, subtopic3, 3);

	// TODO: dodělat
	if (strcmp("autobackup", subtopic2) == 0) {

		if(strcmp("set", subtopic3) == 0){
			// odpoved je automaticky payload prichozi zpravy
			tmp32 = atoi(incomming_payload.c_str());
			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &tmp32, EXTMEM_SIZEOF_AUTOBACKUP);
		} else if (strcmp("get", subtopic3) == 0){
			Byzance::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &tmp32, EXTMEM_SIZEOF_AUTOBACKUP);
			sprintf(response_payload, "%d", (unsigned int)tmp32);
		}

		// (pro debug - cely nazev topicu pro publish je yoda_be:ff:ff:ff:ff:04/config_in/firmware_autobackup/set)
		sprintf(response_topic_name, "yoda_%s/config_out/firmware_autobackup/%s", Byzance::_fullID, subtopic3);
		Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

	// TODO: dodělat
	} else if (strcmp("datetime", subtopic2) == 0){

		time_t timestamp;

		if(strcmp("set", subtopic3) == 0){

			timestamp = atoi(incomming_payload.c_str());
			ByzanceLogger::debug("Setting timestamp to %d\n", timestamp);

			// todo: do loggeru přepočet na normální datum a čas

			set_time(timestamp);

			sprintf(response_payload, "ok");

		} else if (strcmp("get", subtopic3) == 0){
			time(&timestamp);
			ByzanceLogger::debug("Timestamp is = %d\n", (unsigned int)timestamp);
			sprintf(response_payload, "%d", (unsigned int) timestamp);
		}

		sprintf(response_topic_name, "yoda_%s/config_out/datetime/%s", Byzance::_fullID, subtopic3);
		Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

	// TODO: dodělat
	} else if (strcmp("version", subtopic2) == 0){

		if(strcmp("core", subtopic3) == 0){
			sprintf(response_payload, "%s: %d.%d.%d", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_SUBMINOR);
		} else if (strcmp("library", subtopic3) == 0){
			sprintf(response_payload, "%s: %d.%d.%d", (char*)BYZANCE_LIB_NAME, (unsigned int)BYZANCE_LIB_VERSION_MAJOR, (unsigned int)BYZANCE_LIB_VERSION_MINOR, (unsigned int)BYZANCE_LIB_VERSION_SUBMINOR);
		} else if(strcmp("bootloader", subtopic3) == 0){
			char bootloader_version[4];
			// načte z externí flashky verzi bootloaderu
			Byzance::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_VERSION, bootloader_version, EXTMEM_SIZEOF_BOOTLOADER_VERSION);
			sprintf(response_payload, "%c: %d.%d.%d", bootloader_version[0], (unsigned int)bootloader_version[1], (unsigned int)bootloader_version[2], (unsigned int)bootloader_version[3]);
		}

		snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/config_out/version/%s", Byzance::_fullID, subtopic3);
		Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

	// TODO: dodělat
	} else if (strcmp("firmware_timestamp", subtopic2) == 0){

		snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/config_out/firmware_datetime/%s", Byzance::_fullID, subtopic3);
		Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);
	}

  // TODO: vyhodit
	//Thread::wait(10);
	*/

}

#endif
