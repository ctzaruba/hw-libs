#include "MQTTInfo.h"
#include "LowpanBR.h"
#include "IODA_general.h"
#include "HttpServer.h"



ExtMem*				MQTTInfo::_extmem;
NetworkInterface*	MQTTInfo::_itf;

worker_result		MQTTInfo::_result;

Callback<void(worker_result*)>	MQTTInfo::_req_done;


void MQTTInfo::init(picojson::object* json_outcomming, ExtMem *extmem){

	_result.json_out = json_outcomming;

	_extmem = extmem;

}

void MQTTInfo::init_itf(NetworkInterface* itf){
	_itf	= itf;
}

void MQTTInfo::process(picojson::value& json_data_incomming, string& subtopic_incomming){

	UNUSED(json_data_incomming);

	TOPIC_INFO_TRACE("info: callback\n");

	/*****************************************************
	 *
	 *     TOPIC TARGET
	 *
	 *****************************************************/
	if (subtopic_incomming.compare("target") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting target\n");

		(*_result.json_out)["target"] = picojson::value(TOSTRING_TARGET(__BUILD_TARGET__));
		TOPIC_INFO_INFO("info: target = %s\n", TOSTRING_TARGET(__BUILD_TARGET__));

		_result.rc = ERROR_CODE_OK;
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC CPULOAD
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("cpuload") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting cpuload\n");

		(*_result.json_out)["cpuload"] = picojson::value((double)ByzanceCore::cpu_load);
		TOPIC_INFO_INFO("info: cpuload = %u\n", ByzanceCore::cpu_load);

		_result.rc = ERROR_CODE_OK;
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     ALIAS
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("alias") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting alias\n");

		char buff[64];
		int rc = Configurator::get_alias(buff);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			(*_result.json_out)["alias"] = picojson::value(buff);
			TOPIC_INFO_INFO("info: alias = %s\n", buff);
			_result.rc = ERROR_CODE_OK;
		}


		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     BLREPORT
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("blreport") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting blreport\n");

		uint32_t tmp32 = 0;

		int rc = Configurator::get_blreport(&tmp32);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			(*_result.json_out)["blreport"] = picojson::value((double)tmp32);

			TOPIC_INFO_INFO("info: blreport = %d\n", (int)tmp32);

			_result.rc = ERROR_CODE_OK;
		}
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     WDENABLE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("wdenable") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting wdenable\n");

		uint32_t tmp32 = 0;

		int rc = Configurator::get_wdenable(&tmp32);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{

			if(tmp32){
				(*_result.json_out)["wdenable"] = picojson::value(true);
			} else {
				(*_result.json_out)["wdenable"] = picojson::value(false);
			}

			TOPIC_INFO_INFO("info: wdenable = %d\n", (int)tmp32);

			_result.rc = ERROR_CODE_OK;
		}
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     WDTIME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("wdtime") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting wdtime\n");

		uint32_t tmp32 = 0;

		int rc = Configurator::get_wdtime(&tmp32);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			(*_result.json_out)["wdtime"] = picojson::value((double)tmp32);

			TOPIC_INFO_INFO("info: wdtime = %d\n", (int)tmp32);

			_result.rc = ERROR_CODE_OK;
		}
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     BACKUPTIME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("backuptime") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting backuptime\n");

		uint32_t tmp32 = 0;

		int rc = Configurator::get_backuptime(&tmp32);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			(*_result.json_out)["backuptime"] = picojson::value((double)tmp32);

			TOPIC_INFO_INFO("info: backuptime = %d\n", (int)tmp32);

			_result.rc = ERROR_CODE_OK;
		}
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     LOWPANBR
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("lowpanbr") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting lowpanbr\n");

		uint32_t tmp32 = 0;

		int rc = Configurator::get_lowpanbr(&tmp32);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			if(tmp32){
				(*_result.json_out)["lowpanbr"] = picojson::value(true);
			} else {
				(*_result.json_out)["lowpanbr"] = picojson::value(false);
			}

			TOPIC_INFO_INFO("info: lowpanbr = %d\n", (int)tmp32);

			_result.rc = ERROR_CODE_OK;
		}
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     AUTOJUMP
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("autojump") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting autojump\n");

		uint32_t tmp32 = 0;

		int rc = Configurator::get_autojump(&tmp32);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			(*_result.json_out)["autojump"] = picojson::value((double)tmp32);

			TOPIC_INFO_INFO("info: autojump = %d\n", (int)tmp32);

			_result.rc = ERROR_CODE_OK;
		}
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC VERSION
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("version") == 0) {

		char buffer[32];
		string component;
		struct_binary tmp_bin;

		TOPIC_INFO_TRACE("info: version: homer is requesting component version\n");

		// compulsory label "component"
		if(!json_data_incomming.contains("component")){
			_result.rc = ERROR_CODE_MISSING_LABEL;
			_req_done(&_result);
			return;
		}

		// copy from JSON label to string
		component.assign(json_data_incomming.get("component").get<string>());
		// copy component to response JSON
		(*_result.json_out)["component"] = picojson::value(component.c_str());

		// load corresponding component info from extmem
		if(strcmp(component.c_str(), "firmware")==0){
			TOPIC_INFO_INFO("info: version: component FIRMWARE\n");
			BinManager::get_bin_info(BIN_COMPONENT_FIRMWARE, &tmp_bin);
		} else if(strcmp(component.c_str(), "bootloader")==0){
			TOPIC_INFO_INFO("info: version: component BOOTLOADER\n");
			BinManager::get_bin_info(BIN_COMPONENT_BOOTLOADER, &tmp_bin);
		} else if(strcmp(component.c_str(), "backup")==0){
			TOPIC_INFO_INFO("info: version: component BACKUP\n");
			BinManager::get_bin_info(BIN_COMPONENT_BACKUP, &tmp_bin);
		} else if(strcmp(component.c_str(), "buffer")==0){
			TOPIC_INFO_INFO("info: version: component BUFFER\n");
			BinManager::get_bin_info(BIN_COMPONENT_BUFFER, &tmp_bin);
		} else {
			_result.rc = ERROR_CODE_UNKNOWN_LABEL;
			_req_done(&_result);
			return;
		}

		(*_result.json_out)["size"] = picojson::value((double)tmp_bin.size);
		TOPIC_INFO_INFO("info: version: size = %d\n", tmp_bin.size);

		(*_result.json_out)["crc"] = picojson::value((double)tmp_bin.crc);
		TOPIC_INFO_INFO("info: version: crc = 0x%08X\n", tmp_bin.crc);

		(*_result.json_out)["build_id"] = picojson::value(tmp_bin.build_id);
		TOPIC_INFO_INFO("info: version: build_id = %s\n", tmp_bin.build_id);

		(*_result.json_out)["version"] = picojson::value(tmp_bin.version);
		TOPIC_INFO_INFO("info: version: version = %s\n", tmp_bin.version);

		(*_result.json_out)["timestamp"] = picojson::value((double)tmp_bin.timestamp);
		TOPIC_INFO_INFO("info: version: timestamp = %u\n", tmp_bin.timestamp);

		(*_result.json_out)["usr_version"] = picojson::value(tmp_bin.usr_version);
		TOPIC_INFO_INFO("info: version: usr_version = %s\n", tmp_bin.usr_version);

		(*_result.json_out)["usr_name"] = picojson::value(tmp_bin.usr_name);
		TOPIC_INFO_INFO("info: version: usr_name = %s\n", tmp_bin.usr_name);

		char buff[16];

		BinManager::name_state(tmp_bin.state, buff);
		(*_result.json_out)["state"] = picojson::value(buff);
		TOPIC_INFO_INFO("info: version: state - %s\n", buff);

		_result.rc = ERROR_CODE_OK;
		_req_done(&_result);
		return;


	/*****************************************************
	 *
	 *     TOPIC MAC
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("mac") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting MAC address\n");

		// determine mac address
		char mac_addr[32];
		get_mac_address(mac_addr);
		(*_result.json_out)["mac"] = picojson::value(mac_addr);
		TOPIC_INFO_INFO("info: mac: %s\n", mac_addr);

		_result.rc = ERROR_CODE_OK;
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC IP
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("ip") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting IP\n");

		// todo: nejaky define
		const char *ip;
		ip = _itf->get_ip_address();

		(*_result.json_out)["ip"] = picojson::value(ip);
		TOPIC_INFO_INFO("info: ip: %s\n", ip);

		_result.rc = ERROR_CODE_OK;
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC MEMSIZE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("memsize") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting memsize\n");

		// maximální velikost bootloaderu v bytech
		(*_result.json_out)["bootloader"] = picojson::value((double)INTMEM_SIZEOF_BOOTLOADER);
		TOPIC_INFO_INFO("info: memsize: bootloader = %d\n", INTMEM_SIZEOF_BOOTLOADER);

		// maximální velikost firmware v bytech
		(*_result.json_out)["firmware"] = picojson::value((double)INTMEM_SIZEOF_BOOTLOADER);
		TOPIC_INFO_INFO("info: memsize: firmware = %d\n", INTMEM_SIZEOF_BOOTLOADER);

		// maximální velikost backupu v bytech
		(*_result.json_out)["buffer"] = picojson::value((double)EXTMEM_SIZEOF_BACKUP);
		TOPIC_INFO_INFO("info: memsize: backup = %d\n", EXTMEM_SIZEOF_BACKUP);

		// maximální velikost bufferu pro binárky v bytech
		(*_result.json_out)["buffer"] = picojson::value((double)EXTMEM_SIZEOF_BUFFER);
		TOPIC_INFO_INFO("info: memsize: buffer = %d\n", EXTMEM_SIZEOF_BUFFER);

		_result.rc = ERROR_CODE_OK;
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC DATETIME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("datetime") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting datetime\n");

		time_t timestamp = 0;
		time(&timestamp);

		(*_result.json_out)["datetime"] = picojson::value((double)timestamp);
		TOPIC_INFO_INFO("info: datetime = %u\n", (unsigned int)timestamp);

		_result.rc = ERROR_CODE_OK;
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC TIMEOFFSET
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("timeoffset") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting timeoffset\n");

		int tmp32 = 0;

		int rc = Configurator::get_timeoffset(&tmp32);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			(*_result.json_out)["timeoffset"] = picojson::value((double)tmp32);

			TOPIC_INFO_INFO("info: timeoffset = %d\n", (int)tmp32);

			_result.rc = ERROR_CODE_OK;
		}
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC TIMESYNC
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("timesync") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting timesync\n");

		uint32_t tmp32 = 0;
		int rc = Configurator::get_timesync(&tmp32);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			if(tmp32){
				(*_result.json_out)["timesync"] = picojson::value(true);
			} else {
				(*_result.json_out)["timesync"] = picojson::value(false);
			}

			TOPIC_INFO_INFO("info: timesync = %d\n", tmp32);

			_result.rc = ERROR_CODE_OK;
		}
		_req_done(&_result);
		return;


	/*****************************************************
	 *
	 *     TOPIC UPTIME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("uptime") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting uptime\n");

		(*_result.json_out)["uptime"] = picojson::value((double)ByzanceCore::uptime);
		TOPIC_INFO_INFO("info: uptime = %u\n", (unsigned int)ByzanceCore::uptime);

		_result.rc = ERROR_CODE_OK;
		_req_done(&_result);
		return;


	/*****************************************************
	 *
	 *     TOPIC DEVICE_COUNTER
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("device_counter") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting device_counter\n");

#if BYZANCE_SUPPORTS_PROTOCOL
		TOPIC_INFO_TRACE("info: device_counter: devlist lock\n");
		if(DevList::lock() != DEVLIST_OK){
			TOPIC_INFO_ERROR("info: device_counter - nepodarilo se locknout devlist, vracim error\n");

			_result.rc = ERROR_CODE_GENERAL_ERROR;
			_req_done(&_result);
			return;
		}

		(*_result.json_out)["device_counter"] = picojson::value((double)(DevList::get_list_length()));
		TOPIC_INFO_INFO("info: device_counter = %u\n", (unsigned int)DevList::get_list_length());
		TOPIC_INFO_TRACE("info: device_counter: devlist unlock\n");
		DevList::unlock();
#else
		TOPIC_INFO_WARNING("info: device_counter: devlist feature unsupported\n");
		(*_result.json_out)["device_counter"] = picojson::value((double)0);
#endif

		_result.rc = ERROR_CODE_OK;
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC AUTOBACKUP
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("autobackup") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting autobackup\n");

		uint32_t tmp32 = 0;
		int rc = Configurator::get_autobackup(&tmp32);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else {
			if(tmp32){
				(*_result.json_out)["autobackup"] = picojson::value(true);
				TOPIC_INFO_INFO("info: autobackup = true\n");
			} else {
				(*_result.json_out)["autobackup"] = picojson::value(false);
				TOPIC_INFO_DEBUG("info: autobackup = false\n");
			}

			_result.rc = ERROR_CODE_OK;
		}
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC STATE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("state") == 0) {

		bin_state_t state;

		char buff[16];

		TOPIC_INFO_TRACE("info: homer is requesting state\n");

		/*
		 * BUFFER
		 */
		BinManager::get_state(BIN_COMPONENT_BUFFER, &state);
		BinManager::name_state(state, buff);
		(*_result.json_out)["buffer"] = picojson::value(buff);
		TOPIC_INFO_INFO("info: state buffer - %s\n", buff);

		/*
		 * BACKUP
		 */
		BinManager::get_state(BIN_COMPONENT_BACKUP, &state);
		BinManager::name_state(state, buff);
		(*_result.json_out)["backup"] = picojson::value(buff);
		TOPIC_INFO_INFO("info: state backup - %s\n", buff);

		_result.rc = ERROR_CODE_OK;
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC NORMAL_MQTT_CONNECTION
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("normal_mqtt_connection") == 0) {

		mqtt_connection tmp_mqtt;

		TOPIC_INFO_TRACE("info: homer is requesting normal_mqtt_connection\n");

		MqttManager::get_connection(MQTT_NORMAL, &tmp_mqtt);

		string buffer;
		char port_char[10];
		sprintf(port_char, "%d", (unsigned int)tmp_mqtt.port);

		buffer+=tmp_mqtt.hostname;
		buffer+=":";
		buffer+=port_char;

		(*_result.json_out)["connection"] = picojson::value(buffer);
		TOPIC_INFO_INFO("info: normal_mqtt_connection %s\n", buffer.c_str());

		_result.rc = ERROR_CODE_OK;
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC BACKUP_MQTT_CONNECTION
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("backup_mqtt_connection") == 0) {

		mqtt_connection tmp_mqtt;

		TOPIC_INFO_TRACE("info: homer is requesting backup_mqtt_connection\n");

		MqttManager::get_connection(MQTT_BACKUP, &tmp_mqtt);

		string buffer;
		char port_char[10];
		sprintf(port_char, "%u", (unsigned int)tmp_mqtt.port);

		buffer+=tmp_mqtt.hostname;
		buffer+=":";
		buffer+=port_char;

		(*_result.json_out)["connection"] = picojson::value(buffer);
		TOPIC_INFO_INFO("info: backup_mqtt_connection = %s\n", buffer.c_str());

		_result.rc = ERROR_CODE_OK;
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC CONSOLE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("console") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting console\n");

		bool en;
		en = Console::enabled();

		(*_result.json_out)["console"] = picojson::value(en);

		if(en){
			TOPIC_INFO_INFO("info: console enabled\n");
		} else {
			TOPIC_INFO_INFO("info: console disabled\n");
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

		TOPIC_INFO_TRACE("info: homer is requesting webview\n");

		uint32_t tmp32 = 0;
		int rc = Configurator::get_webview(&tmp32);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			if(tmp32){
				(*_result.json_out)["webview"] = picojson::value(true);
			} else {
				(*_result.json_out)["webview"] = picojson::value(false);
			}

			TOPIC_INFO_INFO("info: webview = %d\n", tmp32);

			_result.rc = ERROR_CODE_OK;
		}
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC WEBPORT
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("webport") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting webport\n");

		uint32_t tmp32 = 0;
		int rc = Configurator::get_webport(&tmp32);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			(*_result.json_out)["webport"] = picojson::value((double)tmp32);

			TOPIC_INFO_INFO("info: webport = %u\n", (unsigned int)tmp32);

			_result.rc = ERROR_CODE_OK;
		}
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC NETSOURCE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("netsource") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting netsource\n");

		uint32_t tmp32 = 0;
		int rc = Configurator::get_netsource(&tmp32);
		if(rc){
			_result.rc = ERROR_CODE_LOCK_ERROR;
		}else{

			switch(tmp32){
			case NETSOURCE_DISABLED:
				(*_result.json_out)["netsource"] = picojson::value("disabled");
				TOPIC_INFO_INFO("info: netsource = disabled\n");
				break;
			case NETSOURCE_ETHERNET:
				(*_result.json_out)["netsource"] = picojson::value("ethernet");
				TOPIC_INFO_INFO("info: netsource = ethernet\n");
				break;
			case NETSOURCE_WIFI:
				(*_result.json_out)["netsource"] = picojson::value("wifi");
				TOPIC_INFO_INFO("info: netsource = wifi\n");
				break;
			case NETSOURCE_6LOWPAN:
				(*_result.json_out)["netsource"] = picojson::value("6lowpan");
				TOPIC_INFO_INFO("info: netsource = 6lowpan\n");
				break;
			default:
				(*_result.json_out)["netsource"] = picojson::value("unknown");
				TOPIC_INFO_INFO("info: netsource = unknown\n");
			}

			_result.rc = ERROR_CODE_OK;
		}
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC REVISION
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("revision") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting revision\n");

		char buffer[32];
		sprintf(buffer, "0x%02X", (unsigned int)get_revision());

		(*_result.json_out)["revision"] = picojson::value(buffer);

		TOPIC_INFO_INFO("info: revision = %s\n", buffer);

		_result.rc = ERROR_CODE_OK;
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     TOPIC THREADS
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("threads") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting revision\n");

		char buffer[256], buffer2[64];


		sprintf(buffer, "%d %%", ByzanceCore::cpu_load);
		(*_result.json_out)["_CPU load_"] = picojson::value(buffer);

		//////// ByzanceClient ////////
		get_name_state(ByzanceClient::get_state(), buffer2);
		sprintf(buffer, "size=%4d, free=%4d, used=%4d, max=%4d, %s",
				(int)ByzanceClient::get_stack_size(),
				(int)ByzanceClient::get_free_stack(),
				(int)ByzanceClient::get_used_stack(),
				(int)ByzanceClient::get_max_stack(),
				buffer2);
		(*_result.json_out)["ByzanceClient"] = picojson::value(buffer);

		//////// LowpanBR ////////
		/*get_name_state(LowpanBR::get_thread_state(), buffer2);
		sprintf(buffer, "size=%4d, free=%4d, used=%4d, max=%4d, %s",
				(int)LowpanBR::get_stack_size(),
				(int)LowpanBR::get_free_stack(),
				(int)LowpanBR::get_used_stack(),
				(int)LowpanBR::get_max_stack(),
				buffer2);
		(*_result.json_out)["LowpanBR"] = picojson::value(buffer);*/


		//////// Byzance ////////
		get_name_state(Byzance::get_state(), buffer2);
		sprintf(buffer, "size=%4d, free=%4d, used=%4d, max=%4d, %s",
				(int)Byzance::get_stack_size(),
				(int)Byzance::get_free_stack(),
				(int)Byzance::get_used_stack(),
				(int)Byzance::get_max_stack(),
				buffer2);
		(*_result.json_out)["Byzance"] = picojson::value(buffer);


		//////// HttpServer ////////
		get_name_state(HttpServer::get_state(), buffer2);
		sprintf(buffer, "size=%4d, free=%4d, used=%4d, max=%4d, %s",
				(int)HttpServer::get_stack_size(),
				(int)HttpServer::get_free_stack(),
				(int)HttpServer::get_used_stack(),
				(int)HttpServer::get_max_stack(),
				buffer2);
		(*_result.json_out)["HttpServer"] = picojson::value(buffer);

		_result.rc = ERROR_CODE_OK;
		_req_done(&_result);
		return;

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {

		_result.rc = ERROR_CODE_UNKNOWN_TOPIC;
		_req_done(&_result);
		return;
	}

	_result.rc = ERROR_CODE_GENERAL_ERROR;
	_req_done(&_result);
	return;

}

void MQTTInfo::attach_done(void (*function)(worker_result*)) {
	TOPIC_INFO_TRACE("info: attaching done callback\n");
	_req_done = callback(function);
}
