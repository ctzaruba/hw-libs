#include "MQTTSettings.h"

ExtMem*				MQTTSettings::_extmem;
picojson::object*	MQTTSettings::_json_outcomming;

Callback<void(worker_result*)>	MQTTSettings::_req_done;

void MQTTSettings::init(picojson::object* json_outcomming, ExtMem *extmem){
	_json_outcomming = json_outcomming;
	_extmem = extmem;
}

void MQTTSettings::process(picojson::value& json_data_incomming, string& subtopic_incomming){

	/*
	 * result struct
	 */
	worker_result result;
	string topic_out;
	topic_out.assign("settings_out/");
	topic_out.append(subtopic_incomming);
	result.topic = &topic_out;
	result.json_out = _json_outcomming;

	 // vložím od ochozího jsonu stejný mid, jako je příchozí mid
	(*_json_outcomming)["mid"] = picojson::value(json_data_incomming.get("mid").get<string>().c_str());

	TOPIC_SETTINGS_TRACE("settings: callback\n");

	/*****************************************************
	 *
	 *     TOPIC ALIAS
	 *
	 *****************************************************/
	if (subtopic_incomming.compare("alias") == 0) {

		TOPIC_SETTINGS_INFO("settings: alias\n");

		char buff[64];

		strcpy(buff, json_data_incomming.get("value").get<string>().c_str());

		int rc = Configurator::set_alias(buff);
		if(rc){
			TOPIC_SETTINGS_ERROR("settings: Configurator fail %d\n",rc);
			result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			result.rc = ERROR_CODE_OK;
		}

		// label "value" is copied to response
		(*_json_outcomming)["value"] = picojson::value(json_data_incomming.get("value").get<string>());
		TOPIC_SETTINGS_DEBUG("settings: alias = %s\n", buff);
		_req_done(&result);
		return;

	/*****************************************************
	 *
	 *     TOPIC DATETIME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("datetime") == 0) {

		TOPIC_SETTINGS_INFO("settings: datetime\n");

		uint32_t tmp32 = 0;
		int rc = 0;

		rc = Configurator::get_timesync(&tmp32);

		if((!rc)&&(tmp32)){
			time_t timestamp;
			timestamp = (uint32_t)(round(json_data_incomming.get("value").get<double>()));
			set_time(timestamp);
			TOPIC_SETTINGS_DEBUG("settings: time is updated to %u\n",(unsigned int)timestamp);
			result.rc = ERROR_CODE_OK;

		} else {
			TOPIC_SETTINGS_ERROR("settings: time request refused\n");
			result.rc = ERROR_CODE_SETTINGS_TIME_REFUSED;
		}

		// label "value" is copied to response
		(*_json_outcomming)["value"] = picojson::value(json_data_incomming.get("value").get<double>());

		_req_done(&result);
		return;

	/*****************************************************
	 *
	 *     TOPIC TIMEOFFSET
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("timeoffset") == 0) {

		// todo dodělat

	/*****************************************************
	 *
	 *     TOPIC TIMESYNC
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("timesync") == 0) {

		// todo dodělat

	/*****************************************************
	 *
	 *     TOPIC AUTOBACKUP
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("autobackup") == 0) {

		TOPIC_SETTINGS_INFO("settings: autobackup\n");
		bool ab_value = json_data_incomming.get("value").get<bool>();

		int rc = Configurator::set_autobackup(ab_value);
		if(rc){
			TOPIC_SETTINGS_ERROR("settings: Configurator fail %d\n",rc);
			result.rc = ERROR_CODE_LOCK_ERROR;
		}else {
			result.rc = ERROR_CODE_OK;
		}

		(*_json_outcomming)["value"] = picojson::value(ab_value);
		TOPIC_SETTINGS_DEBUG("settings: autobackup is %d\n",ab_value);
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

			// všechno před dvojtečkou je hostname
			strcpy(tmp_mqtt.hostname, buffer.substr(0, pos).c_str());
			// všechno za dvojtečkou je port
			// Stack Overflow: Any time you think about atoi, use strtol instead
			tmp_mqtt.port		= strtoul((char*)buffer.substr(pos+1).c_str(), NULL, 10);

			MqttManager::set_hostname(MQTT_NORMAL, tmp_mqtt.hostname);
			MqttManager::set_port(MQTT_NORMAL, tmp_mqtt.port);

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

			// všechno před dvojtečkou je hostname
			strcpy(tmp_mqtt.hostname, buffer.substr(0, pos).c_str());
			// všechno za dvojtečkou je port
			// Stack Overflow: Any time you think about atoi, use strtol instead
			tmp_mqtt.port		= strtoul((char*)buffer.substr(pos+1).c_str(), NULL, 10);

			MqttManager::set_hostname(MQTT_BACKUP, tmp_mqtt.hostname);
			MqttManager::set_port(MQTT_BACKUP, tmp_mqtt.port);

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



		int rc = 0;
		uint32_t tmp32 = 0;

		tmp32 = json_data_incomming.get("value").get<bool>();

		rc = Configurator::set_webview(tmp32);
		if(rc){
			TOPIC_SETTINGS_ERROR("settings: Configurator fail %d\n",rc);
			result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			result.rc = ERROR_CODE_OK;
		}

		(*_json_outcomming)["value"] = picojson::value((bool)tmp32);
		TOPIC_SETTINGS_INFO("settings: webview = %d\n",tmp32);
		_req_done(&result);
		return;



	/*****************************************************
	 *
	 *     TOPIC WEBPORT
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("webport") == 0) {

		TOPIC_SETTINGS_INFO("settings: webport\n");

		int rc = 0;
		uint32_t tmp32 = 0;

		tmp32 = (unsigned int)json_data_incomming.get("value").get<double>();

		rc = Configurator::set_webport(tmp32);
		if(rc){
			TOPIC_SETTINGS_ERROR("settings: Configurator fail %d\n",rc);
			result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			result.rc = ERROR_CODE_OK;
		}

		(*_json_outcomming)["value"] = picojson::value((double)tmp32);

		TOPIC_SETTINGS_INFO("settings: webport = %u\n", (unsigned int)tmp32);

		_req_done(&result);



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

void MQTTSettings::attach_done(void (*function)(worker_result*)) {
	TOPIC_SETTINGS_TRACE("commands: attaching done callback\n");
	_req_done = callback(function);
}
