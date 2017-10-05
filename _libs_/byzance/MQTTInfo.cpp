#if defined(TARGET_BYZANCE_YODAG2) || \
    defined(TARGET_BYZANCE_YODAG3E)

#include "MQTTInfo.h"

ExtMem*				MQTTInfo::_extmem;
NetworkInterface*	MQTTInfo::_itf;

picojson::object*	MQTTInfo::_json_outcomming;

Callback<void(worker_result*)>	MQTTInfo::_req_done;

void MQTTInfo::init(picojson::object* json_outcomming, ExtMem *extmem){
	_json_outcomming = json_outcomming;
	_extmem = extmem;

}

void MQTTInfo::init_itf(NetworkInterface* itf){
	_itf	= itf;
}

void MQTTInfo::process(picojson::value& json_data_incomming, string& subtopic_incomming){

	UNUSED(json_data_incomming);

	/*
	 * result struct
	 */
	worker_result result;
	string topic_out;
	topic_out.assign("info_out/");
	topic_out.append(subtopic_incomming);
	result.topic = &topic_out;
	result.json_out = _json_outcomming;

	 // vložím od ochozího jsonu stejný mid, jako je příchozí mid
	(*_json_outcomming)["mid"] = picojson::value(json_data_incomming.get("mid").get<string>().c_str());

	TOPIC_INFO_TRACE("info: callback\n");

	/*****************************************************
	 *
	 *     TOPIC TARGET
	 *
	 *****************************************************/
	if (subtopic_incomming.compare("target") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting target\n");

		#if defined(TARGET_BYZANCE_YODAG2)
			(*_json_outcomming)["target"] = picojson::value("BYZANCE_YODAG2");
			TOPIC_INFO_INFO("info: target = %s\n", "BYZANCE_YODAG2");

		#elif defined(TARGET_BYZANCE_YODAG3E)
			(*_json_outcomming)["target"] = picojson::value("BYZANCE_YODAG3E");
			TOPIC_INFO_INFO("info: target = %s\n", "BYZANCE_YODAG3E");

		#else
			#error "Unknown target in YodaG2Info.cpp";
		#endif

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
		return;

	/*****************************************************
	 *
	 *     TOPIC CPULOAD
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("cpuload") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting cpuload\n");

		(*_json_outcomming)["cpuload"] = picojson::value((double)ByzanceCore::cpu_load);
		TOPIC_INFO_INFO("info: cpuload = %u\n", ByzanceCore::cpu_load);

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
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
			TOPIC_INFO_ERROR("info: could not get alias");
			result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			(*_json_outcomming)["alias"] = picojson::value(buff);
			TOPIC_INFO_INFO("info: alias = %s\n", buff);
			result.rc = ERROR_CODE_OK;
		}


		_req_done(&result);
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
			TOPIC_INFO_ERROR("info: version: missing label 'component'\n");

			result.rc = ERROR_CODE_MISSING_LABEL;
			_req_done(&result);
			return;
		}

		// copy from JSON label to string
		component.assign(json_data_incomming.get("component").get<string>());
		// copy component to response JSON
		(*_json_outcomming)["component"] = picojson::value(component.c_str());

		// load corresponding component info from extmem
		if(strcmp(component.c_str(), "firmware")==0){
			TOPIC_INFO_INFO("info: version: component FIRMWARE\n");
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &tmp_bin, sizeof(struct_binary));
		} else if(strcmp(component.c_str(), "bootloader")==0){
			TOPIC_INFO_INFO("info: version: component BOOTLOADER\n");
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER, &tmp_bin, sizeof(struct_binary));
		} else if(strcmp(component.c_str(), "backup")==0){
			TOPIC_INFO_INFO("info: version: component BACKUP\n");
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &tmp_bin, sizeof(struct_binary));
		} else if(strcmp(component.c_str(), "buffer")==0){
			TOPIC_INFO_INFO("info: version: component BUFFER\n");
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &tmp_bin, sizeof(struct_binary));
		} else {
			TOPIC_INFO_ERROR("info: version: UNKNOWN COMPONENT label\n");

			result.rc = ERROR_CODE_UNKNOWN_LABEL;
			_req_done(&result);
			return;
		}

		sprintf(buffer, "%c%u.%u.%u", (char)tmp_bin.version_name, (unsigned int)tmp_bin.version_major, (unsigned int)tmp_bin.version_minor, (unsigned int)tmp_bin.version_patch);
		(*_json_outcomming)["version"] = picojson::value(buffer);
		TOPIC_INFO_INFO("info: version: version = %s\n", buffer);

		(*_json_outcomming)["size"] = picojson::value((double)tmp_bin.size);
		TOPIC_INFO_INFO("info: version: size = %d\n", tmp_bin.size);

		(*_json_outcomming)["crc"] = picojson::value((double)tmp_bin.crc);
		TOPIC_INFO_INFO("info: version: crc = 0x%08X\n", tmp_bin.crc);

		(*_json_outcomming)["timestamp"] = picojson::value((double)tmp_bin.timestamp);
		TOPIC_INFO_INFO("info: version: timestamp = %u\n", tmp_bin.timestamp);

		(*_json_outcomming)["build_id"] = picojson::value(tmp_bin.build_id);
		TOPIC_INFO_INFO("info: version: build_id = %s\n", tmp_bin.build_id);

		(*_json_outcomming)["name"] = picojson::value(tmp_bin.name);
		TOPIC_INFO_INFO("info: version: name = %s\n", tmp_bin.name);

		switch(tmp_bin.state){
			case BINSTRUCT_STATE_INVALID:
				(*_json_outcomming)["state"] = picojson::value("invalid");
				TOPIC_INFO_INFO("info: version: state = invalid\n");
				break;
			case BINSTRUCT_STATE_VALID:
				(*_json_outcomming)["state"] = picojson::value("valid");
				TOPIC_INFO_INFO("info: version: state = valid\n");
				break;
			case BINSTRUCT_STATE_ERASING:
				(*_json_outcomming)["state"] = picojson::value("erasing");
				TOPIC_INFO_INFO("info: version: state = erasing\n");
				break;
			case BINSTRUCT_STATE_ERASED:
				(*_json_outcomming)["state"] = picojson::value("erased");
				TOPIC_INFO_INFO("info: version: state = erased\n");
				break;
			default:
				(*_json_outcomming)["state"] = picojson::value("unknown");
				TOPIC_INFO_INFO("info: version: state = unknown\n");
				break;
		}

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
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
		(*_json_outcomming)["mac"] = picojson::value(mac_addr);
		TOPIC_INFO_INFO("info: mac: %s\n", mac_addr);

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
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

		(*_json_outcomming)["ip"] = picojson::value(ip);
		TOPIC_INFO_INFO("info: ip: %s\n", ip);

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
		return;

	/*****************************************************
	 *
	 *     TOPIC MEMSIZE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("memsize") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting memsize\n");

		// maximální velikost bootloaderu v bytech
		(*_json_outcomming)["bootloader"] = picojson::value((double)INTMEM_SIZEOF_BOOTLOADER);
		TOPIC_INFO_INFO("info: memsize: bootloader = %d\n", INTMEM_SIZEOF_BOOTLOADER);

		// maximální velikost firmware v bytech
		(*_json_outcomming)["firmware"] = picojson::value((double)INTMEM_SIZEOF_BOOTLOADER);
		TOPIC_INFO_INFO("info: memsize: firmware = %d\n", INTMEM_SIZEOF_BOOTLOADER);

		// maximální velikost backupu v bytech
		(*_json_outcomming)["buffer"] = picojson::value((double)EXTMEM_SIZEOF_BACKUP);
		TOPIC_INFO_INFO("info: memsize: backup = %d\n", EXTMEM_SIZEOF_BACKUP);

		// maximální velikost bufferu pro binárky v bytech
		(*_json_outcomming)["buffer"] = picojson::value((double)EXTMEM_SIZEOF_BUFFER);
		TOPIC_INFO_INFO("info: memsize: buffer = %d\n", EXTMEM_SIZEOF_BUFFER);

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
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

		(*_json_outcomming)["datetime"] = picojson::value((double)timestamp);
		TOPIC_INFO_INFO("info: datetime = %u\n", (unsigned int)timestamp);

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
		return;

	/*****************************************************
	 *
	 *     TOPIC UPTIME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("uptime") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting uptime\n");

		(*_json_outcomming)["uptime"] = picojson::value((double)ByzanceCore::uptime);
		TOPIC_INFO_INFO("info: uptime = %u\n", (unsigned int)ByzanceCore::uptime);

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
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

			result.rc = ERROR_CODE_GENERAL_ERROR;
			_req_done(&result);
			return;
		}

		(*_json_outcomming)["device_counter"] = picojson::value((double)(DevList::get_list_length()));
		TOPIC_INFO_INFO("info: device_counter = %u\n", (unsigned int)DevList::get_list_length());
		TOPIC_INFO_TRACE("info: device_counter: devlist unlock\n");
		DevList::unlock();
#else
		TOPIC_INFO_WARNING("info: device_counter: devlist feature unsupported\n");
		(*_json_outcomming)["device_counter"] = picojson::value((double)0);
#endif

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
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
			TOPIC_INFO_ERROR("info: could not get alias");
			result.rc = ERROR_CODE_LOCK_ERROR;
		}else {
			if(tmp32){
				(*_json_outcomming)["autobackup"] = picojson::value(true);
				TOPIC_INFO_INFO("info: autobackup = true\n");
			} else {
				(*_json_outcomming)["autobackup"] = picojson::value(false);
				TOPIC_INFO_DEBUG("info: autobackup = false\n");
			}

			result.rc = ERROR_CODE_OK;
		}
		_req_done(&result);
		return;

	/*****************************************************
	 *
	 *     TOPIC STATE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("state") == 0) {

		bin_state_t state;

		TOPIC_INFO_TRACE("info: homer is requesting state\n");

		/*
		 * BUFFER
		 */
		BinManager::get_state(BIN_COMPONENT_BUFFER, &state);

		switch(state){
		case BINSTRUCT_STATE_INVALID:
			(*_json_outcomming)["buffer"] = picojson::value("invalid");
			TOPIC_INFO_INFO("info: state buffer - invalid");
			break;
		case BINSTRUCT_STATE_VALID:
			(*_json_outcomming)["buffer"] = picojson::value("valid");
			TOPIC_INFO_INFO("info: state buffer - valid");
			break;
		case BINSTRUCT_STATE_ERASING:
			(*_json_outcomming)["buffer"] = picojson::value("erasing");
			TOPIC_INFO_INFO("info: state buffer - erasing");
			break;
		case BINSTRUCT_STATE_ERASED:
			(*_json_outcomming)["buffer"] = picojson::value("erased");
			TOPIC_INFO_INFO("info: state buffer - erased");
			break;
		default:
			(*_json_outcomming)["buffer"] = picojson::value("unknown");
			TOPIC_INFO_INFO("info: state = %s\n", "unknown");
		}

		/*
		 * BACKUP
		 */
		BinManager::get_state(BIN_COMPONENT_BACKUP, &state);

		switch(state){
		case BINSTRUCT_STATE_INVALID:
			(*_json_outcomming)["backup"] = picojson::value("invalid");
			TOPIC_INFO_INFO("info: state backup = invalid");
			break;
		case BINSTRUCT_STATE_VALID:
			(*_json_outcomming)["backup"] = picojson::value("valid");
			TOPIC_INFO_INFO("info: state = valid");
			break;
		case BINSTRUCT_STATE_ERASING:
			(*_json_outcomming)["backup"] = picojson::value("erasing");
			TOPIC_INFO_INFO("info: state = erasing");
			break;
		case BINSTRUCT_STATE_ERASED:
			(*_json_outcomming)["backup"] = picojson::value("erased");
			TOPIC_INFO_INFO("info: state = erased");
			break;
		default:
			(*_json_outcomming)["backup"] = picojson::value("unknown");
			TOPIC_INFO_INFO("info: state = %s\n", "unknown");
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

		struct_mqtt tmp_mqtt;

		TOPIC_INFO_TRACE("info: homer is requesting normal_mqtt_connection\n");

		MqttManager::get_connection(MQTT_NORMAL, &tmp_mqtt);

		string buffer;
		char port_char[10];
		sprintf(port_char, "%d", (unsigned int)tmp_mqtt.port);

		buffer+=tmp_mqtt.hostname;
		buffer+=":";
		buffer+=port_char;

		(*_json_outcomming)["connection"] = picojson::value(buffer);
		TOPIC_INFO_INFO("info: normal_mqtt_connection %s\n", buffer.c_str());

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
		return;

	/*****************************************************
	 *
	 *     TOPIC BACKUP_MQTT_CONNECTION
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("backup_mqtt_connection") == 0) {

		struct_mqtt tmp_mqtt;

		TOPIC_INFO_TRACE("info: homer is requesting backup_mqtt_connection\n");

		MqttManager::get_connection(MQTT_BACKUP, &tmp_mqtt);

		string buffer;
		char port_char[10];
		sprintf(port_char, "%u", (unsigned int)tmp_mqtt.port);

		buffer+=tmp_mqtt.hostname;
		buffer+=":";
		buffer+=port_char;

		(*_json_outcomming)["connection"] = picojson::value(buffer);
		TOPIC_INFO_INFO("info: backup_mqtt_connection = %s\n", buffer.c_str());

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
		return;

	/*****************************************************
	 *
	 *     TOPIC WIFI
	 *
	 *****************************************************/
#if defined(TARGET_BYZANCE_YODAG2)
	} else if (subtopic_incomming.compare("wifi") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting wifi\n");

		char buffer[128];
		struct_wifi_module module;

		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_MODULE, &module, sizeof(struct_wifi_module));

		sprintf(buffer, "%c%d.%d.%d", module.firmware_name, module.firmware_major, module.firmware_minor, module.firmware_patch);
		(*_json_outcomming)["firmware"] = picojson::value(buffer);
		TOPIC_INFO_INFO("info: wifi: firmware = %s for homer\n", buffer);

		(*_json_outcomming)["mac"] = picojson::value(module.mac);
		TOPIC_INFO_INFO("info: wifi: MAC = %s for homer\n", buffer);

		(*_json_outcomming)["espid"] = picojson::value((double)module.espid);
		TOPIC_INFO_INFO("info: wifi: espid = %d for homer\n", module.espid);

		(*_json_outcomming)["flashid"] = picojson::value((double)module.flashid);
		TOPIC_INFO_INFO("info: wifi: flashid = %d for homer\n", module.flashid);

		(*_json_outcomming)["flashsize"] = picojson::value((double)module.flashsize);
		TOPIC_INFO_INFO("info: wifi: flashsize = %d for homer\n", module.flashsize);

		(*_json_outcomming)["flashspeed"] = picojson::value((double)module.flashspeed);
		TOPIC_INFO_INFO("info: wifi: flashspeed = %d for homer\n", module.flashspeed);

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
		return;

	/*****************************************************
	 *
	 *     TOPIC WIFI_SSID
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("wifi_ssid") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting wifi_ssid\n");

		struct_wifi_credentials tmp_credentials;
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));
		(*_json_outcomming)["ssid"] = picojson::value(tmp_credentials.ssid);
		TOPIC_INFO_INFO("info: wifi_ssid = %s\n", tmp_credentials.ssid);

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
		return;

	/*****************************************************
	 *
	 *     TOPIC WIFI_PASSWORD
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("wifi_password") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting wifi_password\n");

		struct_wifi_credentials tmp_credentials;
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));
		(*_json_outcomming)["password"] = picojson::value(tmp_credentials.pass);
		TOPIC_INFO_INFO("settings: wifi_password = %s\n", tmp_credentials.pass);

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
		return;
#endif

	/*****************************************************
	 *
	 *     TOPIC CONSOLE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("console") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting console\n");

		bool en;
		en = Console::enabled();

		(*_json_outcomming)["console"] = picojson::value(en);

		if(en){
			TOPIC_INFO_INFO("info: console enabled\n");
		} else {
			TOPIC_INFO_INFO("info: console disabled\n");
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

		TOPIC_INFO_TRACE("info: homer is requesting webview\n");

		uint32_t tmp32 = 0;
		int rc = Configurator::get_webview(&tmp32);
		if(rc){
			TOPIC_INFO_ERROR("info: could not get alias");
			result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			if(tmp32){
				(*_json_outcomming)["webview"] = picojson::value(true);
			} else {
				(*_json_outcomming)["webview"] = picojson::value(false);
			}

			TOPIC_INFO_INFO("info: webview = %d\n", tmp32);

			result.rc = ERROR_CODE_OK;
		}
		_req_done(&result);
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
			TOPIC_INFO_ERROR("info: could not get alias");
			result.rc = ERROR_CODE_LOCK_ERROR;
		}else{
			(*_json_outcomming)["webport"] = picojson::value((double)tmp32);

			TOPIC_INFO_INFO("info: webport = %u\n", (unsigned int)tmp32);

			result.rc = ERROR_CODE_OK;
		}
		_req_done(&result);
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

		(*_json_outcomming)["revision"] = picojson::value(buffer);

		TOPIC_INFO_INFO("info: revision = %s\n", buffer);

		result.rc = ERROR_CODE_OK;
		_req_done(&result);
		return;

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {

		TOPIC_INFO_ERROR("info: unknown subtopic\n");

		result.rc = ERROR_CODE_UNKNOWN_TOPIC;
		_req_done(&result);
		return;
	}

	TOPIC_INFO_ERROR("info: general error\n");

	result.rc = ERROR_CODE_GENERAL_ERROR;
	_req_done(&result);
	return;

}

void MQTTInfo::attach_done(void (*function)(worker_result*)) {
	TOPIC_INFO_TRACE("info: attaching done callback\n");
	_req_done = callback(function);
}



#endif /* TARGETS DEFINED */
