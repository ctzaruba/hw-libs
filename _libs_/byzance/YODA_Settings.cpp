#if defined(TARGET_BYZANCE_YODAG2) || \
    defined(TARGET_BYZANCE_YODAG3E)

#include "YODA_Settings.h"

ExtMem*				YODASettings::_extmem;
picojson::object*	YODASettings::_json_outcomming;
struct_config_yoda*	YODASettings::_config;

Callback<void(worker_result*)>	YODASettings::_req_done;

void YODASettings::init(picojson::object* json_outcomming, struct_config_yoda *config, ExtMem *extmem){
	_json_outcomming = json_outcomming;
	_config = config;
	_extmem = extmem;
}

void YODASettings::process(picojson::value& json_data_incomming, string& subtopic_incomming){

	/*
	 * result struct
	 */
	worker_result result;
	string topic_out;
	topic_out.assign("settings_out/");
	topic_out.append(subtopic_incomming);
	result.topic = &topic_out;
	result.json_out = _json_outcomming;

	 // vložím od ochozího jsonu stejný messageId, jako je příchozí messageId
	(*_json_outcomming)["mid"] = picojson::value(json_data_incomming.get("mid").get<string>().c_str());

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
		_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));

		TOPIC_SETTINGS_DEBUG("settings: alias = %s\n", config.alias);

		// label "value" is copied to response
		(*_json_outcomming)["value"] = picojson::value(json_data_incomming.get("value").get<double>());

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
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

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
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
			_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));
			(*_json_outcomming)["value"] = picojson::value(true);

		// autobackup on
		} else {
			config.autobackup = 0;
			TOPIC_SETTINGS_DEBUG("settings: autobackup is 'false'\n");
			_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));
			(*_json_outcomming)["value"] = picojson::value(false);
		}

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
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
			_extmem->secure_write(EXTPART_CONFIG,EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));

			TOPIC_SETTINGS_INFO("settings: normal_mqtt_connection: hostname:port = %s:%u\n", tmp_mqtt.hostname, tmp_mqtt.port);

			(*_json_outcomming)["value"] = picojson::value(buffer);

			result.rc = ERROR_CODE_OK;
			_req_done(&result);
			return;

		} else {

			result.rc = ERROR_CODE_GENERAL_ERROR;
			_req_done(&result);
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
			_extmem->secure_write(EXTPART_CONFIG,EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

			TOPIC_SETTINGS_INFO("settings: backup_mqtt_connection: hostname:port = %s:%u\n", tmp_mqtt.hostname, tmp_mqtt.port);

			(*_json_outcomming)["value"] = picojson::value(buffer);

			result.rc = ERROR_CODE_OK;
			_req_done(&result);
			return;

		} else {

			result.rc = ERROR_CODE_GENERAL_ERROR;
			_req_done(&result);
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
		_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));

		(*_json_outcomming)["value"] = picojson::value(tmp_credentials.ssid);

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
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
		_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));

		(*_json_outcomming)["value"] = picojson::value(tmp_credentials.pass);

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
		return;

	/*****************************************************
	 *
	 *     TOPIC CONSOLE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("console") == 0) {

		TOPIC_SETTINGS_INFO("settings: console\n");

		bool en;
		en = json_data_incomming.get("value").get<bool>();
		Console::enable(en);

		(*_json_outcomming)["value"] = picojson::value(en);

		if(en){
			TOPIC_SETTINGS_INFO("settings: console enabled\n");
		} else {
			TOPIC_SETTINGS_INFO("settings: console disabled\n");
		}

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
		return;

	/*****************************************************
	 *
	 *     TOPIC WEBVIEW
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("webview") == 0) {

		TOPIC_SETTINGS_INFO("settings: webview\n");

		_config->webview = json_data_incomming.get("value").get<bool>();

		(*_json_outcomming)["value"] = picojson::value((bool)_config->webview);

		if(_config->webview){
			TOPIC_SETTINGS_INFO("settings: webview enabled\n");
		} else {
			TOPIC_SETTINGS_INFO("settings: webview disabled\n");
		}

		_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &_config, sizeof(struct_config_yoda));

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
		return;

	/*****************************************************
	 *
	 *     TOPIC WEBPORT
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("webport") == 0) {

		TOPIC_SETTINGS_INFO("settings: webport\n");

		_config->webport = (unsigned int)json_data_incomming.get("value").get<double>();

		(*_json_outcomming)["value"] = picojson::value((double)_config->webport);

		TOPIC_SETTINGS_INFO("settings: webport = %u\n", (unsigned int)_config->webport);

		_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &_config, sizeof(struct_config_yoda));

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
		return;

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {

		TOPIC_SETTINGS_ERROR("settings: unknown subtopic\n");

		result.rc = ERROR_CODE_UNKNOWN_TOPIC;
		_req_done(&result);
		return;
	}

	TOPIC_SETTINGS_ERROR("settings: general error\n");

	result.rc = ERROR_CODE_GENERAL_ERROR;
	_req_done(&result);
	return;



}

void YODASettings::attach_done(void (*function)(worker_result*)) {
	TOPIC_SETTINGS_TRACE("commands: attaching done callback\n");
	_req_done = callback(function);
}

#endif /* TARGETS DEFINED */
