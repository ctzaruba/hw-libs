#if defined(TARGET_BYZANCE_WRLSKITG2) || \
    defined(TARGET_BYZANCE_BUSKITG2)

#include "DeviceG2Settings.h"

IntMem *DeviceG2Settings::_intmem;
Sender *DeviceG2Settings::_sender;

picojson::object*	DeviceG2Settings::_json_outcomming;

struct_config_device*	DeviceG2Settings::_config;

Callback<void(worker_result*)>	DeviceG2Settings::_req_done;

void DeviceG2Settings::init(picojson::object* json_outcomming, struct_config_device* config, IntMem* intmem, Sender *sender){
	_json_outcomming = json_outcomming;
	_config = config;
	_intmem = intmem;
	_sender = sender;
}

uint32_t DeviceG2Settings::process(picojson::value& json_data_incomming, string& subtopic_incomming){

	TOPIC_SETTINGS_TRACE("settings: callback\n");

	/*****************************************************
	 *
	 *     TOPIC DATETIME
	 *
	 *****************************************************/
	if (subtopic_incomming.compare("datetime") == 0) {

		TOPIC_SETTINGS_INFO("settings: datetime\n");

		time_t timestamp;
		timestamp = (uint32_t)(round(json_data_incomming.get("value").get<double>()));
		set_time(timestamp);
		TOPIC_SETTINGS_DEBUG("settings: new time is %u\n",(unsigned int)timestamp);

		// label "value" is copied to response
		(*_json_outcomming)["value"] = picojson::value(json_data_incomming.get("value").get<double>());

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {

		TOPIC_SETTINGS_ERROR("settings: unknown subtopic\n");

		return ERROR_CODE_UNKNOWN_TOPIC;

	}

	TOPIC_SETTINGS_ERROR("settings: general error\n");

	return ERROR_CODE_GENERAL_ERROR;

}

#endif /* TARGETS DEFINED */
