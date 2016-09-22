#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)

#include "DeviceG2Settings.h"

IntMem *DeviceG2Settings::_intmem;
Sender *DeviceG2Settings::_sender;

void DeviceG2Settings::init(IntMem* intmem, Sender *sender){
	DeviceG2Settings::_intmem = intmem;
	DeviceG2Settings::_sender = sender;
}

uint32_t DeviceG2Settings::process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming){

	ByzanceLogger::info("settings: callback\n");

	/*****************************************************
	 *
	 *     TOPIC DATETIME
	 *
	 *****************************************************/
	if (subtopic_incomming.compare("datetime") == 0) {

		ByzanceLogger::info("settings: datetime\n");

		time_t timestamp;
		timestamp = (uint32_t)(round(json_data_incomming.get("value").get<double>()));
		set_time(timestamp);
		ByzanceLogger::debug("settings: new time is %u\n",(unsigned int)timestamp);

		// label "value" is copied to response
		json_object_outcomming["value"] = picojson::value(json_data_incomming.get("value").get<double>());

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {

		ByzanceLogger::error("settings: unknown subtopic\n");

		return ERROR_CODE_UNKNOWN_TOPIC;

	}

	ByzanceLogger::error("settings: general error\n");

	return ERROR_CODE_GENERAL_ERROR;

}

#endif
