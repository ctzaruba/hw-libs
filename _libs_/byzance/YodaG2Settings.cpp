#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2Settings.h"

char YodaG2Settings::process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming, ExtMem *extmem){

	ByzanceLogger::info("SETTINGS CALLBACK\n");

	/*****************************************************
	 *
	 *     TOPIC DATETIME
	 *
	 *****************************************************/
	if (subtopic_incomming.compare("datetime") == 0) {

		ByzanceLogger::log("matched topic settings/datetime\n");

		time_t timestamp;
		timestamp = (uint32_t)(round(json_data_incomming.get("value").get<double>()));
		set_time(timestamp);
		ByzanceLogger::log("Setting time to %u\n",(unsigned int)timestamp);

		// label "value" is copied to response
		json_object_outcomming["value"] = picojson::value(json_data_incomming.get("value").get<double>());

		return SETTINGS_OK;

	/*****************************************************
	 *
	 *     TOPIC AUTOBACKUP
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("autobackup") == 0) {

		ByzanceLogger::log("matched topic settings/autobackup\n");

		uint32_t autobackup;

		// autobackup on
		if(json_data_incomming.get("value").get<bool>()){
			autobackup = 1;

			ByzanceLogger::log("Setting autobackup to 'true'\n");

			extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &autobackup, EXTMEM_SIZEOF_AUTOBACKUP);
			json_object_outcomming["value"] = picojson::value(true);

		// autobackup on
		} else {
			autobackup = 0;

			ByzanceLogger::log("Setting autobackup to 'false'\n");

			extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &autobackup, EXTMEM_SIZEOF_AUTOBACKUP);
			json_object_outcomming["value"] = picojson::value(false);
		}

		return SETTINGS_OK;

	/*****************************************************
	 *
	 *     TOPIC MQTT_DEBUG
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("mqtt_debug") == 0) {

		ByzanceLogger::log("matched topic settings/mqtt_debug\n");

		uint32_t mqtt_debug;

		// mqtt debug on
		if(json_data_incomming.get("value").get<bool>()){
			mqtt_debug = 1;

			ByzanceLogger::log("Setting mqtt_debug to 'true'\n");

			extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_DEBUG, &mqtt_debug, EXTMEM_SIZEOF_MQTT_DEBUG);
			json_object_outcomming["value"] = picojson::value(true);

		// mqtt debug off
		} else {
			mqtt_debug = 0;

			ByzanceLogger::log("Setting mqtt_debug to 'false'\n");

			extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_DEBUG, &mqtt_debug, EXTMEM_SIZEOF_MQTT_DEBUG);
			json_object_outcomming["value"] = picojson::value(false);
		}

		return SETTINGS_OK;

	/*****************************************************
	 *
	 *     TOPIC MQTT_DEBUG_LEVEL
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("mqtt_debug_level") == 0) {

		ByzanceLogger::log("matched topic settings/mqtt_debug_level\n");

		uint32_t mqtt_debug_level;
		mqtt_debug_level = (uint32_t)round(json_data_incomming.get("value").get<double>());

		ByzanceLogger::log("Setting mqtt_debug_level to %d\n", (int)mqtt_debug_level);

		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_DEBUG, &mqtt_debug_level, EXTMEM_SIZEOF_MQTT_DEBUG);

		json_object_outcomming["value"] = picojson::value((double)mqtt_debug_level);

		return SETTINGS_OK;

	/*****************************************************
	 *
	 *     TOPIC NORMAL_MQTT_CONNECTION
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("normal_mqtt_connection") == 0) {

		json_object_outcomming["value"] = picojson::value("todo");

		return SETTINGS_OK;

	/*****************************************************
	 *
	 *     TOPIC BACKUP_MQTT_CONNECTION
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("backup_mqtt_connection") == 0) {

		json_object_outcomming["value"] = picojson::value("todo");

		return SETTINGS_OK;

	/*****************************************************
	 *
	 *     TOPIC WIFI_USERNAME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("wifi_username") == 0) {

		json_object_outcomming["value"] = picojson::value("todo");

		return SETTINGS_OK;

	/*****************************************************
	 *
	 *     TOPIC WIFI_PASSWORD
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("wifi_password") == 0) {

		json_object_outcomming["value"] = picojson::value("todo");

		return SETTINGS_OK;

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {

		return SETTINGS_UNKNOWN_SUBTOPIC;
	}

}

#endif
