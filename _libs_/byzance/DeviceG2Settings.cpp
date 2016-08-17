#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)

#include "DeviceG2Settings.h"

void DeviceG2Settings::process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming){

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

		json_object_outcomming["status"] = picojson::value("ok");
		// label "value" is copied to response
		json_object_outcomming["value"] = picojson::value(json_data_incomming.get("value").get<double>());

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {

		// unknown subtopic
		ByzanceLogger::error("*** ERROR: unknown subtopic\n");
		json_object_outcomming["status"] = picojson::value("error");
		json_object_outcomming["error"] = picojson::value("unknown subtopic");
	}

}

#endif
