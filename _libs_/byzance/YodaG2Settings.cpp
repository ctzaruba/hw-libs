#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2Settings.h"

ExtMem *YodaG2Settings::_extmem;

picojson::object *YodaG2Settings::_json_outcomming;

Callback<void(int)>	YodaG2Settings::_req_done;

void YodaG2Settings::init(picojson::object* json_outcomming, ExtMem *extmem){
	_extmem = extmem;

	_json_outcomming = json_outcomming;
}

void YodaG2Settings::process(picojson::value& json_data_incomming, string& subtopic_incomming){

	TOPIC_SETTINGS_TRACE("settings: callback\n");

	/*****************************************************
	 *
	 *     TOPIC ALIAS
	 *
	 *****************************************************/
	if (subtopic_incomming.compare("alias") == 0) {

		TOPIC_SETTINGS_INFO("settings: alias\n");

		struct_config_yoda config;
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));
		strcpy(config.alias, json_data_incomming.get("value").get<string>().c_str());
		_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));

		TOPIC_SETTINGS_DEBUG("settings: alias = %s\n", config.alias);

		// label "value" is copied to response
		(*_json_outcomming)["value"] = picojson::value(json_data_incomming.get("value").get<double>());

		_req_done(ERROR_CODE_OK);
		return;

	/*****************************************************
	 *
	 *     TOPIC DATETIME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("datetime") == 0) {

		TOPIC_SETTINGS_INFO("settings: datetime\n");

		time_t timestamp;
		timestamp = (uint32_t)(round(json_data_incomming.get("value").get<double>()));
		set_time(timestamp);
		TOPIC_SETTINGS_DEBUG("settings: time is %u\n",(unsigned int)timestamp);

		// label "value" is copied to response
		(*_json_outcomming)["value"] = picojson::value(json_data_incomming.get("value").get<double>());

		_req_done(ERROR_CODE_OK);
		return;

	/*****************************************************
	 *
	 *     TOPIC AUTOBACKUP
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("autobackup") == 0) {

		TOPIC_SETTINGS_INFO("settings: autobackup\n");

		struct_config_yoda config;
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));

		// autobackup on
		if(json_data_incomming.get("value").get<bool>()){
			config.autobackup = 1;
			TOPIC_SETTINGS_DEBUG("settings: autobackup is 'true'\n");
			_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));
			(*_json_outcomming)["value"] = picojson::value(true);

		// autobackup on
		} else {
			config.autobackup = 0;
			TOPIC_SETTINGS_DEBUG("settings: autobackup is 'false'\n");
			_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));
			(*_json_outcomming)["value"] = picojson::value(false);
		}

		_req_done(ERROR_CODE_OK);
		return;

	/*****************************************************
	 *
	 *     TOPIC NORMAL_MQTT_CONNECTION
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("normal_mqtt_connection") == 0) {

		TOPIC_SETTINGS_INFO("settings: normal_mqtt_connection\n");

		string buffer;
		buffer = json_data_incomming.get("value").get<string>();

		std::size_t pos;
		pos=buffer.find(":");
		if (pos!=std::string::npos){

			struct_mqtt tmp_mqtt;

			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));
			// všechno před dvojtečkou je hostname
			strcpy(tmp_mqtt.hostname, buffer.substr(0, pos).c_str());
			// všechno za dvojtečkou je port
			// Stack Overflow: Any time you think about atoi, use strtol instead
			tmp_mqtt.port		= strtoul((char*)buffer.substr(pos+1).c_str(), NULL, 10);
			_extmem->write_data(EXTPART_CONFIG,EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));

			TOPIC_SETTINGS_INFO("settings: normal_mqtt_connection: hostname:port = %s:%u\n", tmp_mqtt.hostname, tmp_mqtt.port);

			(*_json_outcomming)["value"] = picojson::value(buffer);

			_req_done(ERROR_CODE_OK);
			return;

		} else {

			_req_done(ERROR_CODE_GENERAL_ERROR);
			return;
		}


	/*****************************************************
	 *
	 *     TOPIC BACKUP_MQTT_CONNECTION
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("backup_mqtt_connection") == 0) {

		TOPIC_SETTINGS_INFO("settings: backup_mqtt_connection\n");

		string buffer;
		buffer = json_data_incomming.get("value").get<string>();

		std::size_t pos;
		pos=buffer.find(":");
		if (pos!=std::string::npos){

			struct_mqtt tmp_mqtt;

			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));
			// všechno před dvojtečkou je hostname
			strcpy(tmp_mqtt.hostname, buffer.substr(0, pos).c_str());
			// všechno za dvojtečkou je port
			// Stack Overflow: Any time you think about atoi, use strtol instead
			tmp_mqtt.port		= strtoul((char*)buffer.substr(pos+1).c_str(), NULL, 10);
			_extmem->write_data(EXTPART_CONFIG,EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

			TOPIC_SETTINGS_INFO("settings: backup_mqtt_connection: hostname:port = %s:%u\n", tmp_mqtt.hostname, tmp_mqtt.port);

			(*_json_outcomming)["value"] = picojson::value(buffer);

			_req_done(ERROR_CODE_OK);
			return;

		} else {

			_req_done(ERROR_CODE_GENERAL_ERROR);
			return;
		}

	/*****************************************************
	 *
	 *     TOPIC WIFI_SSID
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("wifi_ssid") == 0) {

		TOPIC_SETTINGS_INFO("settings: wifi_ssid\n");

		struct_wifi_credentials tmp_credentials;
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));
		strcpy(tmp_credentials.ssid, json_data_incomming.get("value").get<string>().c_str());
		_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));

		(*_json_outcomming)["value"] = picojson::value(tmp_credentials.ssid);

		_req_done(ERROR_CODE_OK);
		return;

	/*****************************************************
	 *
	 *     TOPIC WIFI_PASSWORD
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("wifi_password") == 0) {

		struct_wifi_credentials tmp_credentials;
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));
		strcpy(tmp_credentials.pass, json_data_incomming.get("value").get<string>().c_str());
		_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));

		(*_json_outcomming)["value"] = picojson::value(tmp_credentials.pass);

		_req_done(ERROR_CODE_OK);
		return;

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {

		TOPIC_SETTINGS_ERROR("settings: unknown subtopic\n");

		_req_done(ERROR_CODE_UNKNOWN_TOPIC);
		return;
	}

	TOPIC_SETTINGS_ERROR("settings: general error\n");

	_req_done(ERROR_CODE_GENERAL_ERROR);
	return;

}

void YodaG2Settings::attach_done(void (*function)(int)) {
	TOPIC_SETTINGS_TRACE("commands: attaching done callback\n");
	_req_done.attach(function);
}

#endif
