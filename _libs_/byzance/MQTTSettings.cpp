#include "MQTTSettings.h"

REGISTER_DEBUG(MQTTSettings);

worker_result		MQTTSettings::_result;

Callback<void(worker_result*)>	MQTTSettings::_req_done;

void MQTTSettings::init(picojson::object* json_outcomming){
	_result.json_out = json_outcomming;
}

void MQTTSettings::process(picojson::value& json_data_incomming, string& subtopic_incomming){

	__TRACE("callback\n");

	/*****************************************************
	 *
	 *     TOPIC ALIAS
	 *
	 *****************************************************/
	if (subtopic_incomming.compare("alias") == 0) {

		__INFO("alias\n");

		char buff[64];

		strcpy(buff, json_data_incomming.get("value").get<string>().c_str());

		int rc = Configurator::set_alias(buff);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			_result.rc = ERROR_CODE_OK;
		}

		// label "value" is copied to response
		(*_result.json_out)["value"] = picojson::value(json_data_incomming.get("value").get<string>());
		__DEBUG(" alias = %s\n", buff);
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC DATETIME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("datetime") == 0) {

		__INFO("datetime\n");

		uint32_t tmp32 = 0;
		int rc = 0;

		rc = Configurator::get_timesync(&tmp32);

		if((!rc)&&(tmp32)){
			time_t timestamp;
			timestamp = (uint32_t)(round(json_data_incomming.get("value").get<double>()));
			set_time(timestamp);
			__DEBUG(" time is updated to %u\n",(unsigned int)timestamp);
			_result.rc = ERROR_CODE_OK;

		} else {
			_result.rc = ERROR_CODE_SETTINGS_TIME_REFUSED;
		}

		// label "value" is copied to response
		(*_result.json_out)["value"] = picojson::value(json_data_incomming.get("value").get<double>());

		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC TIMEOFFSET
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("timeoffset") == 0) {

		__INFO("timeoffset\n");

		int rc = 0;

		// must be signed
		int tmp32 = 0;

		tmp32 = (int)json_data_incomming.get("value").get<double>();
		__ERROR("rcvd timeoffset %d\n", tmp32);

		rc = Configurator::set_timeoffset(tmp32);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			_result.rc = ERROR_CODE_OK;
		}

		(*_result.json_out)["value"] = picojson::value((double)tmp32);
		__INFO("timeoffset = %d\n", (unsigned int)tmp32);
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC TIMESYNC
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("timesync") == 0) {

		__INFO("timesync\n");
		bool val = json_data_incomming.get("value").get<bool>();

		int rc = Configurator::set_timesync(val);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else {
			_result.rc = ERROR_CODE_OK;
		}

		(*_result.json_out)["value"] = picojson::value(val);
		__DEBUG(" timesync is %d\n", val);
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC AUTOBACKUP
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("autobackup") == 0) {

		__INFO("autobackup\n");
		bool val = json_data_incomming.get("value").get<bool>();

		int rc = Configurator::set_autobackup(val);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else {
			_result.rc = ERROR_CODE_OK;
		}

		(*_result.json_out)["value"] = picojson::value(val);
		__DEBUG(" autobackup is %d\n", val);
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC BLREPORT
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("blreport") == 0) {

		__INFO("blreport\n");
		bool val = json_data_incomming.get("value").get<bool>();

		int rc = Configurator::set_blreport(val);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else {
			_result.rc = ERROR_CODE_OK;
		}

		(*_result.json_out)["value"] = picojson::value(val);
		__DEBUG(" blreport is %d\n", val);
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC WDENABLE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("wdenable") == 0) {

		__INFO("wdenable\n");
		bool val = json_data_incomming.get("value").get<bool>();

		int rc = Configurator::set_wdenable(val);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else {
			_result.rc = ERROR_CODE_OK;
		}

		(*_result.json_out)["value"] = picojson::value(val);
		__DEBUG(" wdenable is %d\n", val);
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC WDTIME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("wdtime") == 0) {

		__INFO("wdtime\n");

		int rc = 0;
		uint32_t tmp32 = 0;

		tmp32 = (unsigned int)json_data_incomming.get("value").get<double>();

		rc = Configurator::set_wdtime(tmp32);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			_result.rc = ERROR_CODE_OK;
		}

		(*_result.json_out)["value"] = picojson::value((double)tmp32);
		__INFO("wdtime = %u\n", (unsigned int)tmp32);
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC BACKUPTIME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("backuptime") == 0) {

		__INFO("backuptime\n");

		int rc = 0;
		uint32_t tmp32 = 0;

		tmp32 = (unsigned int)json_data_incomming.get("value").get<double>();

		rc = Configurator::set_backuptime(tmp32);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			_result.rc = ERROR_CODE_OK;
		}

		(*_result.json_out)["value"] = picojson::value((double)tmp32);
		__INFO("backuptime = %u\n", (unsigned int)tmp32);
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC LOWPANBR
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("lowpanbr") == 0) {

		__INFO("lowpanbr\n");
		bool val = json_data_incomming.get("value").get<bool>();

		int rc = Configurator::set_lowpanbr(val);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else {
			_result.rc = ERROR_CODE_OK;
		}

		(*_result.json_out)["value"] = picojson::value(val);
		__DEBUG(" lowpanbr is %d\n", val);
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC AUTOJUMP
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("autojump") == 0) {

		__INFO("autojump\n");

		int rc = 0;
		uint32_t tmp32 = 0;

		tmp32 = (unsigned int)json_data_incomming.get("value").get<double>();

		rc = Configurator::set_autojump(tmp32);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			_result.rc = ERROR_CODE_OK;
		}

		(*_result.json_out)["value"] = picojson::value((double)tmp32);
		__INFO("autojump = %u\n", (unsigned int)tmp32);
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC RESTARTBL
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("restartbl") == 0) {

		__INFO("restartbl\n");
		bool val = json_data_incomming.get("value").get<bool>();

		int rc = Configurator::set_restartbl(val);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else {
			_result.rc = ERROR_CODE_OK;
		}

		(*_result.json_out)["restartbl"] = picojson::value(val);
		__DEBUG("restartbl is %d\n", val);
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC NORMAL_MQTT_CONNECTION
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("normal_mqtt_connection") == 0) {

		__INFO("normal_mqtt_connection\n");

		string buffer;
		buffer = json_data_incomming.get("value").get<string>();

		std::size_t pos;
		pos=buffer.find(":");
		if (pos!=std::string::npos){

			mqtt_connection tmp_mqtt;

			// všechno před dvojtečkou je hostname
			strcpy(tmp_mqtt.hostname, buffer.substr(0, pos).c_str());
			// všechno za dvojtečkou je port
			// Stack Overflow: Any time you think about atoi, use strtol instead
			tmp_mqtt.port		= strtoul((char*)buffer.substr(pos+1).c_str(), NULL, 10);

			MqttManager::set_hostname(MQTT_NORMAL, tmp_mqtt.hostname);
			MqttManager::set_port(MQTT_NORMAL, tmp_mqtt.port);

			__INFO("normal_mqtt_connection: hostname:port = %s:%u\n", tmp_mqtt.hostname, tmp_mqtt.port);

			(*_result.json_out)["value"] = picojson::value(buffer);

			_result.rc = ERROR_CODE_OK;
			_req_done(&_result);
			return;

		} else {

			_result.rc = ERROR_CODE_GENERAL_ERROR;
			_req_done(&_result);
			return;
		}


	/*****************************************************
	 *
	 *     TOPIC BACKUP_MQTT_CONNECTION
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("backup_mqtt_connection") == 0) {

		__INFO("backup_mqtt_connection\n");

		string buffer;
		buffer = json_data_incomming.get("value").get<string>();

		std::size_t pos;
		pos=buffer.find(":");
		if (pos!=std::string::npos){

			mqtt_connection tmp_mqtt;

			// všechno před dvojtečkou je hostname
			strcpy(tmp_mqtt.hostname, buffer.substr(0, pos).c_str());
			// všechno za dvojtečkou je port
			// Stack Overflow: Any time you think about atoi, use strtol instead
			tmp_mqtt.port		= strtoul((char*)buffer.substr(pos+1).c_str(), NULL, 10);

			MqttManager::set_hostname(MQTT_BACKUP, tmp_mqtt.hostname);
			MqttManager::set_port(MQTT_BACKUP, tmp_mqtt.port);

			__INFO("backup_mqtt_connection: hostname:port = %s:%u\n", tmp_mqtt.hostname, tmp_mqtt.port);

			(*_result.json_out)["value"] = picojson::value(buffer);

			_result.rc = ERROR_CODE_OK;
			_req_done(&_result);
			return;

		} else {

			_result.rc = ERROR_CODE_GENERAL_ERROR;
			_req_done(&_result);
			return;
		}

	/*****************************************************
	 *
	 *     TOPIC MQTT USERNAME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("mqtt_username") == 0) {

		__INFO("mqtt_username\n");

		char buff[64];

		strcpy(buff, json_data_incomming.get("value").get<string>().c_str());

		int rc = MqttManager::set_username(buff);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			_result.rc = ERROR_CODE_OK;
		}

		// label "value" is copied to response
		(*_result.json_out)["value"] = picojson::value(json_data_incomming.get("value").get<string>());
		__DEBUG(" mqtt_username = %s\n", buff);
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC MQTT PASSWORD
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("mqtt_password") == 0) {

		__INFO("mqtt_password\n");

		char buff[64];

		strcpy(buff, json_data_incomming.get("value").get<string>().c_str());

		int rc = MqttManager::set_password(buff);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			_result.rc = ERROR_CODE_OK;
		}

		// label "value" is copied to response
		(*_result.json_out)["value"] = picojson::value(json_data_incomming.get("value").get<string>());
		__DEBUG(" mqtt_password = %s\n", buff);
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC CONSOLE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("console") == 0) {

		__INFO("console\n");

		bool en;
		en = json_data_incomming.get("value").get<bool>();
		Console::enable(en);

		(*_result.json_out)["value"] = picojson::value(en);

		if(en){
			__INFO("console enabled\n");
		} else {
			__INFO("console disabled\n");
		}

		_result.rc = ERROR_CODE_OK;
		_req_done(&_result);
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
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			_result.rc = ERROR_CODE_OK;
		}

		(*_result.json_out)["value"] = picojson::value((bool)tmp32);
		__INFO("webview = %d\n",tmp32);
		_req_done(&_result);
		return;



	/*****************************************************
	 *
	 *     TOPIC WEBPORT
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("webport") == 0) {

		__INFO("webport\n");

		int rc = 0;
		uint32_t tmp32 = 0;

		tmp32 = (unsigned int)json_data_incomming.get("value").get<double>();

		rc = Configurator::set_webport(tmp32);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			_result.rc = ERROR_CODE_OK;
		}

		(*_result.json_out)["value"] = picojson::value((double)tmp32);
		__INFO("webport = %u\n", (unsigned int)tmp32);
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC NETSOURCE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("netsource") == 0) {

		__INFO("netsource\n");

		int rc = 0;
		uint32_t tmp32 = 0;

		char buff[64];

		strcpy(buff, json_data_incomming.get("value").get<string>().c_str());

		if(strcmp(buff, "disabled")==0){

			tmp32 = NETSOURCE_DISABLED;
			__INFO("setting netsource = disabled\n");

		} else if(strcmp(buff, "ethernet")==0){

			tmp32 = NETSOURCE_ETHERNET;
			__INFO("setting netsource = ethernet\n");

		} else if(strcmp(buff, "wifi")==0){

			tmp32 = NETSOURCE_WIFI;
			__INFO("setting netsource = wifi\n");

		} else if(strcmp(buff, "6lowpan")==0){

			tmp32 = NETSOURCE_6LOWPAN;
			__INFO("setting netsource = 6lowpan\n");

		}

		rc = Configurator::set_netsource(tmp32);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			_result.rc = ERROR_CODE_OK;
		}

		(*_result.json_out)["value"] = picojson::value(buff);

		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {

		__ERROR("unknown subtopic\n");

		_result.rc = ERROR_CODE_UNKNOWN_TOPIC;
		_req_done(&_result);
		return;
	}

	__ERROR("general error\n");

	_result.rc = ERROR_CODE_GENERAL_ERROR;
	_req_done(&_result);
	return;
}

void MQTTSettings::attach_done(void (*function)(worker_result*)) {
	__TRACE("attaching done callback\n");
	_req_done = callback(function);
}
