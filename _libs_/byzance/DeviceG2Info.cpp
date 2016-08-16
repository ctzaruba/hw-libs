#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)

#include "DeviceG2Info.h"

void DeviceG2Info::parse(char* topic, uint16_t topic_len, char* payload, uint16_t payload_len){

	// připraví odchozí json typu objekt
	picojson::object json_outcomming;
	json_outcomming["type"] = picojson::value("response");

	ByzanceLogger::log("INFO CALLBACK\n");

	char outcomming_topic_name[MQTT_MAX_TOPIC_SIZE];

	/*****************************************************
	 *****************************************************
	 ******
	 ******     PARSE INCOMMING JSON
	 ******
	 *****************************************************
	 *****************************************************/
	picojson::value json_incomming;
	const char * s = payload;
	string err = picojson::parse(json_incomming, s, s + payload_len);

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

			if(json_incomming.contains("messageId")){
				goto logic;
			} else {
				// incomming json doesn't contain label messageId
				ByzanceLogger::error("*** ERROR: missing messageId\n");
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
		ByzanceLogger::error("*** ERROR: invalid JSON\n");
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
	res = get_subtopic(topic, subtopic2, 2);

	/*****************************************************
	 *
	 *     TOPIC FIRMWARE
	 *
	 *****************************************************/
	if (strcmp("firmware", subtopic2) == 0) {
		char buffer[100];

		ByzanceLogger::log("matched topic info/firmware\n");

		json_outcomming["status"] = picojson::value("ok");
		sprintf(buffer, "%s: %u.%u.%u", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_SUBMINOR);
		json_outcomming["version_core"] = picojson::value(buffer);
		sprintf(buffer,"%10s: %d.%d.%d;\n", (char*)BYZANCE_LIB_NAME, (unsigned int)BYZANCE_LIB_VERSION_MAJOR, (unsigned int)BYZANCE_LIB_VERSION_MINOR, (unsigned int)BYZANCE_LIB_VERSION_SUBMINOR);
		json_outcomming["version_lib"] = picojson::value(buffer);
		json_outcomming["version_mbed"] = picojson::value(TOSTRING(MBED_LIBRARY_VERSION));
		json_outcomming["build_id"] = picojson::value(TOSTRING(__BUILD_ID__));
		json_outcomming["build_datetime"] = picojson::value("some value");

	/*****************************************************
	 *
	 *     TOPIC BOOTLOADER
	 *
	 *****************************************************/
	} else if (strcmp("bootloader", subtopic2) == 0) {

		char buffer[100];

		ByzanceLogger::log("matched topic info/bootloader\n");

		json_outcomming["status"] = picojson::value("ok");

		// determine bootloader version
		char bootloader_version[4];
		//Byzance::_intmem->read_data(INTPART_CONFIG, INTMEM_OFFSET_BOOTLOADER_VERSION, bootloader_version, INTMEM_SIZEOF_BOOTLOADER_VERSION);
		sprintf(buffer, "%c: %u.%u.%u", (char)bootloader_version[0], (unsigned int)bootloader_version[1], (unsigned int)bootloader_version[2], (unsigned int)bootloader_version[3]);
		json_outcomming["version_core"] = picojson::value(buffer);

		json_outcomming["version_mbed"] = picojson::value(TOSTRING(MBED_LIBRARY_VERSION));

		// determine bootloader build id
		char bootloader_build_id[EXTMEM_SIZEOF_BOOTLOADER_BUILD_ID];
		//Byzance::_intmem->read_data(INTMEM_CONFIG, INTMEM_OFFSET_BOOTLOADER_BUILD_ID, bootloader_build_id, INTMEM_SIZEOF_BOOTLOADER_BUILD_ID);
		json_outcomming["build_id"] = picojson::value(bootloader_build_id);

		json_outcomming["build_datetime"] = picojson::value("not implemented yet");

	/*****************************************************
	 *
	 *     TOPIC DATETIME
	 *
	 *****************************************************/
	} else if (strcmp("datetime", subtopic2) == 0) {

		ByzanceLogger::log("matched topic info/datetime\n");

		time_t timestamp;

		/*
		 * TODO: na device to nefunguje
		 */
		//time(&timestamp);

		ByzanceLogger::log("requesting timestamp = %u\n", (unsigned int)timestamp);

		json_outcomming["status"] = picojson::value("ok");
		json_outcomming["datetime"] = picojson::value((double)timestamp);

	/*****************************************************
	 *
	 *     TOPIC STATE
	 *
	 *****************************************************/
	} else if (strcmp("state", subtopic2) == 0) {

		ByzanceLogger::log("matched topic info/state\n");

		json_outcomming["status"] = picojson::value("ok");
		json_outcomming["state"] = picojson::value("running");

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {
		// unknown subtopic
		ByzanceLogger::error("ERROR unknown subtopic in info\n");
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


	sprintf(outcomming_topic_name, "info_out/%s", subtopic2);

	Byzance::device_outcomming_message(outcomming_topic_name, strlen(outcomming_topic_name), (char*)str.c_str(), str.length());

}

#endif
