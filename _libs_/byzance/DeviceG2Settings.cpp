#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)

#include "DeviceG2Settings.h"

void DeviceG2Settings::parse(char* topic, uint16_t topic_len, char* payload, uint16_t payload_len){

	// připraví odchozí json typu objekt
	picojson::object json_outcomming;
	json_outcomming["type"] = picojson::value("response");

	ByzanceLogger::log("SETTINGS CALLBACK\n");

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


	sprintf(outcomming_topic_name, "settings_out/%s", subtopic2);

	Byzance::device_outcomming_message(outcomming_topic_name, strlen(outcomming_topic_name), (char*)str.c_str(), str.length());

}

#endif
