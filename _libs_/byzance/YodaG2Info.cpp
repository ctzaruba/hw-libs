#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2Info.h"
#include "byzance_extern_declaration.h"

ExtMem 				*YodaG2Info::_extmem;
EthernetInterface	*YodaG2Info::_eth;
ESP8266				*YodaG2Info::_wifi;




void YodaG2Info::init(ExtMem *extmem, EthernetInterface* eth, ESP8266* wifi){
	_extmem = extmem;
	_eth	= eth;
	_wifi	= wifi;
}

uint32_t YodaG2Info::process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming){

	UNUSED(json_data_incomming);

	TOPIC_INFO_TRACE("info: callback\n");

	/*****************************************************
	 *
	 *     TOPIC TARGET
	 *
	 *****************************************************/
	if (subtopic_incomming.compare("target") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting target\n");

		#if defined(TARGET_BYZANCE_YODAG2)
			json_object_outcomming["target"] = picojson::value("BYZANCE_YODAG2");
			TOPIC_INFO_INFO("info: target = %s\n", "BYZANCE_YODAG2");

		#else
			#error "Unknown target in YodaG2Info.cpp";
		#endif

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC CPULOAD
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("cpuload") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting cpuload\n");

		json_object_outcomming["cpuload"] = picojson::value((double)ByzanceCore::cpu_load);
		TOPIC_INFO_INFO("info: cpuload = %u\n", ByzanceCore::cpu_load);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     ALIAS
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("alias") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting alias\n");

		struct_config_yoda config;
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));

		json_object_outcomming["alias"] = picojson::value(config.alias);
		TOPIC_INFO_INFO("info: alias = %s\n", config.alias);

		return ERROR_CODE_OK;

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
			return ERROR_CODE_MISSING_LABEL;
		}

		// copy from JSON label to string
		component.assign(json_data_incomming.get("component").get<string>());
		// copy component to response JSON
		json_object_outcomming["component"] = picojson::value(component.c_str());

		// load corresponding component info from extmem
		if(strcmp(component.c_str(), "firmware")==0){
			TOPIC_INFO_INFO("info: version: component FIRMWARE\n");
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &tmp_bin, sizeof(struct_binary));

			// Vypis pro experimenty: prozatim ponechano, muze se hodit pri testech.
			TOPIC_INFO_INFO("__BUILD_ID__     = %s (%d)\n", TOSTRING(__BUILD_ID__), strlen(TOSTRING(__BUILD_ID__)));
			TOPIC_INFO_INFO("tmp_bin.build_id = %s (%d)\n", tmp_bin.build_id, strlen(tmp_bin.build_id));
			TOPIC_INFO_INFO("get_build_id     = %s (%d)\n", get_byzance_build_id(), strlen(get_byzance_build_id()));

			// Zkontroluju, jestli jsou Buil ID v externi flashce a beziciho programu shodna. V pripade rozdili vracim ID realne beziciho programu.
			if(strncmp(get_byzance_build_id(), tmp_bin.build_id, strlen(get_byzance_build_id())) != 0){
				// Build ID nejsou sodna, nakopiruju si ID beziciho programu
				TOPIC_INFO_WARNING("Difference in Build IDs: ExtMem=%s (%d), runing=%s (%d)\n", tmp_bin.build_id, strlen(tmp_bin.build_id), get_byzance_build_id(), strlen(get_byzance_build_id()));
				strncpy(tmp_bin.build_id, get_byzance_build_id(), BINARY_BUILD_ID_MAX_LENGTH - 1);

				// Povedlo se nakopirovani?
				if(strncmp(get_byzance_build_id(), tmp_bin.build_id, strlen(get_byzance_build_id())) != 0){
					TOPIC_INFO_ERROR("Difference in Build IDs: unsuccessful copy\n");
				}else{
					TOPIC_INFO_TRACE("Difference in Build IDs: copy successful\n");
				}
			}else{
				// Build ID byla shodna, neni zadny problem.
				TOPIC_INFO_TRACE("Difference in Build IDs: no difference\n");
			}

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
			return ERROR_CODE_UNKNOWN_LABEL;
		}

		sprintf(buffer, "%c%u.%u.%u", (char)tmp_bin.version_name, (unsigned int)tmp_bin.version_major, (unsigned int)tmp_bin.version_minor, (unsigned int)tmp_bin.version_patch);
		json_object_outcomming["version"] = picojson::value(buffer);
		TOPIC_INFO_INFO("info: version: version = %s\n", buffer);

		json_object_outcomming["size"] = picojson::value((double)tmp_bin.size);
		TOPIC_INFO_INFO("info: version: size = %d\n", tmp_bin.size);

		json_object_outcomming["crc"] = picojson::value((double)tmp_bin.crc);
		TOPIC_INFO_INFO("info: version: crc = 0x%08X\n", tmp_bin.crc);

		json_object_outcomming["timestamp"] = picojson::value((double)tmp_bin.timestamp);
		TOPIC_INFO_INFO("info: version: timestamp = %d\n", tmp_bin.timestamp);

		json_object_outcomming["build_id"] = picojson::value(tmp_bin.build_id);
		TOPIC_INFO_INFO("info: version: build_id = %s\n", tmp_bin.build_id);

		json_object_outcomming["name"] = picojson::value(tmp_bin.name);
		TOPIC_INFO_INFO("info: version: name = %s\n", tmp_bin.name);

		return ERROR_CODE_OK;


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
		json_object_outcomming["mac"] = picojson::value(mac_addr);
		TOPIC_INFO_INFO("info: mac: %s\n", mac_addr);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC IP
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("ip") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting IP\n");

		// todo: nejaky define
		const char *ip;
		ip = _eth->get_ip_address();

		json_object_outcomming["ip"] = picojson::value(ip);
		TOPIC_INFO_INFO("info: ip: %s\n", ip);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC MEMSIZE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("memsize") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting memsize\n");

		// maximální velikost bootloaderu v bytech
		json_object_outcomming["bootloader"] = picojson::value((double)MEMSIZE_BOOTLOADER);
		TOPIC_INFO_INFO("info: memsize: bootloader = %d\n", MEMSIZE_BOOTLOADER);

		// maximální velikost firmware v bytech
		json_object_outcomming["firmware"] = picojson::value((double)MEMSIZE_FIRMWARE);
		TOPIC_INFO_INFO("info: memsize: firmware = %d\n", MEMSIZE_FIRMWARE);

		// maximální velikost bufferu pro binárky v bytech
		json_object_outcomming["buffer"] = picojson::value((double)MEMSIZE_BUFFER);
		TOPIC_INFO_INFO("info: memsize: buffer = %d\n", MEMSIZE_BUFFER);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC DATETIME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("datetime") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting datetime\n");

		time_t timestamp = 0;
		time(&timestamp);

		json_object_outcomming["datetime"] = picojson::value((double)timestamp);
		TOPIC_INFO_INFO("info: datetime = %u\n", (unsigned int)timestamp);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC UPTIME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("uptime") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting uptime\n");

		json_object_outcomming["uptime"] = picojson::value((double)ByzanceCore::uptime);
		TOPIC_INFO_INFO("info: uptime = %u\n", (unsigned int)ByzanceCore::uptime);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC DEVICE_COUNTER
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("device_counter") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting device_counter\n");

		TOPIC_INFO_TRACE("info: device_counter: devlist lock\n");
		if(DevList::lock() != DEVLIST_OK){
			TOPIC_INFO_ERROR("info: device_counter - nepodarilo se locknout devlist, vracim error\n");
			return ERROR_CODE_GENERAL_ERROR;
		}

		json_object_outcomming["device_counter"] = picojson::value((double)(DevList::get_list_length()));
		TOPIC_INFO_INFO("info: device_counter = %u\n", (unsigned int)DevList::get_list_length());
		TOPIC_INFO_TRACE("info: device_counter: devlist unlock\n");
		DevList::unlock();

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC AUTOBACKUP
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("autobackup") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting autobackup\n");

		struct_config_yoda config;
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));

		if(config.autobackup){
			json_object_outcomming["autobackup"] = picojson::value(true);
			TOPIC_INFO_INFO("info: autobackup = true\n");
		} else {
			json_object_outcomming["autobackup"] = picojson::value(false);
			TOPIC_INFO_DEBUG("info: autobackup = false\n");
		}

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC STATE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("state") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting state\n");

		switch(ByzanceCore::state){
		case STATE_ERASE:
			json_object_outcomming["state"] = picojson::value("erase");
			TOPIC_INFO_INFO("info: state = %s\n", "erase");
			break;
		case STATE_RUNNING:
			json_object_outcomming["state"] = picojson::value("running");
			TOPIC_INFO_INFO("info: state = %s\n", "running");
			break;
		case STATE_UPLOAD:
			json_object_outcomming["state"] = picojson::value("upload");
			TOPIC_INFO_INFO("info: state = %s\n", "upload");
			break;
		default:
			json_object_outcomming["state"] = picojson::value("unknown");
			TOPIC_INFO_INFO("info: state = %s\n", "unknown");
		}

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC MQTT_DEBUG
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("mqtt_debug") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting mqtt_debug\n");

		struct_config_yoda config;
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));

		json_object_outcomming["mqtt_debug"] = picojson::value((double)config.mqtt_debug);
		TOPIC_INFO_INFO("info: mqtt_debug = %u\n", config.mqtt_debug);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC MQTT_DEBUG_LEVEL
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("mqtt_debug_level") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting mqtt_debug_level\n");

		struct_config_yoda config;
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));
		json_object_outcomming["mqtt_debug"] = picojson::value((double)config.mqtt_debug_level);
		TOPIC_INFO_INFO("info: mqtt_debug_level = %d\n", (int)config.mqtt_debug_level);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC NORMAL_MQTT_CONNECTION
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("normal_mqtt_connection") == 0) {

		struct_mqtt tmp_mqtt;

		TOPIC_INFO_TRACE("info: homer is requesting normal_mqtt_connection\n");

		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));

		string buffer;
		char port_char[10];
		sprintf(port_char, "%d", (unsigned int)tmp_mqtt.port);

		buffer+=tmp_mqtt.hostname;
		buffer+=":";
		buffer+=port_char;

		json_object_outcomming["connection"] = picojson::value(buffer);
		TOPIC_INFO_INFO("info: normal_mqtt_connection %s\n", buffer.c_str());

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC BACKUP_MQTT_CONNECTION
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("backup_mqtt_connection") == 0) {

		struct_mqtt tmp_mqtt;

		TOPIC_INFO_TRACE("info: homer is requesting backup_mqtt_connection\n");

		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

		string buffer;
		char port_char[10];
		sprintf(port_char, "%d", tmp_mqtt.port);

		buffer+=tmp_mqtt.hostname;
		buffer+=":";
		buffer+=port_char;

		json_object_outcomming["connection"] = picojson::value(buffer);
		TOPIC_INFO_INFO("info: backup_mqtt_connection = %s\n", buffer.c_str());

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC WIFI
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("wifi") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting wifi\n");

		char buffer[128];
		struct_wifi_module module;

		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_MODULE, &module, sizeof(struct_wifi_module));

		sprintf(buffer, "%c%d.%d.%d", module.firmware_name, module.firmware_major, module.firmware_minor, module.firmware_patch);
		json_object_outcomming["firmware"] = picojson::value(buffer);
		TOPIC_INFO_INFO("info: wifi: firmware = %s for homer\n", buffer);

		json_object_outcomming["mac"] = picojson::value(module.mac);
		TOPIC_INFO_INFO("info: wifi: MAC = %s for homer\n", buffer);

		json_object_outcomming["espid"] = picojson::value((double)module.espid);
		TOPIC_INFO_INFO("info: wifi: espid = %d for homer\n", tmp32);

		json_object_outcomming["flashid"] = picojson::value((double)module.flashid);
		TOPIC_INFO_INFO("info: wifi: flashid = %d for homer\n", tmp32);

		json_object_outcomming["flashsize"] = picojson::value((double)module.flashsize);
		TOPIC_INFO_INFO("info: wifi: flashsize = %d for homer\n", tmp32);

		json_object_outcomming["flashspeed"] = picojson::value((double)module.flashspeed);
		TOPIC_INFO_INFO("info: wifi: flashspeed = %d for homer\n", tmp32);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC WIFI_SSID
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("wifi_ssid") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting wifi_ssid\n");

		struct_wifi_credentials tmp_credentials;
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));
		json_object_outcomming["ssid"] = picojson::value(tmp_credentials.ssid);
		TOPIC_INFO_INFO("info: wifi_ssid = %s\n", tmp_credentials.ssid);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC WIFI_PASSWORD
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("wifi_password") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting wifi_password\n");

		struct_wifi_credentials tmp_credentials;
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));
		json_object_outcomming["password"] = picojson::value(tmp_credentials.pass);
		TOPIC_INFO_INFO("settings: wifi_password = %s\n", tmp_credentials.pass);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {

		TOPIC_INFO_ERROR("info: unknown subtopic\n");
		return ERROR_CODE_UNKNOWN_TOPIC;
	}

	TOPIC_INFO_ERROR("info: general error\n");
	return ERROR_CODE_GENERAL_ERROR;

}

#endif
