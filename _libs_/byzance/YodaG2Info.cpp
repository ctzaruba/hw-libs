#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2Info.h"

ExtMem *YodaG2Info::_extmem;

void YodaG2Info::init(ExtMem *extmem){
	_extmem = extmem;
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

		TOPIC_INFO_INFO("info: target\n");

		#if defined(TARGET_BYZANCE_YODAG2)
		json_object_outcomming["target"] = picojson::value("BYZANCE_YODAG2");
		#else
		#error "Unknown target in YodaG2Info.cpp";
		#endif

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC FIRMWARE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("firmware") == 0) {
		char buffer[100];

		TOPIC_INFO_INFO("info: firmware\n");

		sprintf(buffer, "%s: %u.%u.%u", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_SUBMINOR);
		json_object_outcomming["version_core"] = picojson::value(buffer);
		sprintf(buffer,"%s: %d.%d.%d", (char*)BYZANCE_LIB_NAME, (unsigned int)BYZANCE_LIB_VERSION_MAJOR, (unsigned int)BYZANCE_LIB_VERSION_MINOR, (unsigned int)BYZANCE_LIB_VERSION_SUBMINOR);
		json_object_outcomming["version_lib"] = picojson::value(buffer);
		json_object_outcomming["version_mbed"] = picojson::value(TOSTRING(MBED_LIBRARY_VERSION));
		json_object_outcomming["build_id"] = picojson::value(TOSTRING(__BUILD_ID__));

		struct tm tmp_time;
		tmp_time.tm_year	= __BUILD_YEAR_LEN4__ - 1900;	// years since 1900
		tmp_time.tm_mon		= __BUILD_MONTH__ - 1; 			// months since January 0-11
		tmp_time.tm_mday	= __BUILD_DAY__;
		tmp_time.tm_hour	= __BUILD_HOUR__;
		tmp_time.tm_min		= __BUILD_MINUTE__;
		tmp_time.tm_sec		= __BUILD_SECOND__;

		time_t unix_timestamp = mktime(&tmp_time);
		json_object_outcomming["build_datetime"] = picojson::value((double)unix_timestamp);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC BOOTLOADER
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("bootloader") == 0) {

		char buffer[100];

		TOPIC_INFO_INFO("info: bootloader\n");

		// determine bootloader version
		char bootloader_version[4];
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_VERSION, bootloader_version, EXTMEM_SIZEOF_BOOTLOADER_VERSION);
		sprintf(buffer, "%u.%u.%u", (unsigned int)bootloader_version[1], (unsigned int)bootloader_version[2], (unsigned int)bootloader_version[3]);
		json_object_outcomming["version"] = picojson::value(buffer);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC MEMSIZE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("memsize") == 0) {

		TOPIC_INFO_INFO("info: memsize\n");

		// maximální velikost bootloaderu v bytech
		json_object_outcomming["bootloader"] = picojson::value((double)MEMSIZE_BOOTLOADER);

		// maximální velikost firmware v bytech
		json_object_outcomming["firmware"] = picojson::value((double)MEMSIZE_FIRMWARE);

		// maximální velikost bufferu pro binárky v bytech
		json_object_outcomming["buffer"] = picojson::value((double)MEMSIZE_BUFFER);

	/*****************************************************
	 *
	 *     TOPIC DATETIME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("datetime") == 0) {

		TOPIC_INFO_INFO("info: datetime\n");

		time_t timestamp;
		time(&timestamp);

		TOPIC_INFO_DEBUG("info: timestamp = %u\n", (unsigned int)timestamp);

		json_object_outcomming["datetime"] = picojson::value((double)timestamp);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC DEVICE_COUNTER
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("device_counter") == 0) {

		TOPIC_INFO_INFO("info: device_counter\n");

		TOPIC_INFO_DEBUG("info: device_counter = %u\n", (unsigned int)DevList::get_list_length());

		json_object_outcomming["device_counter"] = picojson::value((double)(DevList::get_list_length()));

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC AUTOBACKUP
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("autobackup") == 0) {
		uint32_t autobackup;

		TOPIC_INFO_INFO("info: autobackup\n");

		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &autobackup, EXTMEM_SIZEOF_AUTOBACKUP);

		if(autobackup){
			TOPIC_INFO_DEBUG("info: autobackup = true\n");
			json_object_outcomming["autobackup"] = picojson::value(true);
		} else {
			TOPIC_INFO_DEBUG("info: autobackup = false\n");
			json_object_outcomming["autobackup"] = picojson::value(false);
		}

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC STATE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("state") == 0) {

		TOPIC_INFO_INFO("info: state\n");

		json_object_outcomming["state"] = picojson::value("running");

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC MQTT_DEBUG
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("mqtt_debug") == 0) {

		TOPIC_INFO_INFO("info: mqtt_debug\n");

		uint32_t mqtt_debug = 0;

		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_DEBUG, &mqtt_debug, EXTMEM_SIZEOF_MQTT_DEBUG);

		TOPIC_INFO_DEBUG("info: mqtt_debug = %u\n", mqtt_debug);

		json_object_outcomming["mqtt_debug"] = picojson::value((double)mqtt_debug);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC MQTT_DEBUG_LEVEL
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("mqtt_debug_level") == 0) {

		TOPIC_INFO_INFO("info: mqtt_debug_level\n");

		uint32_t mqtt_debug_level = 0;

		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_DEBUG_LEVEL, &mqtt_debug_level, EXTMEM_SIZEOF_MQTT_DEBUG_LEVEL);

		TOPIC_INFO_DEBUG("info: mqtt_debug_level = %d\n", (int)mqtt_debug_level);

		json_object_outcomming["mqtt_debug"] = picojson::value((double)mqtt_debug_level);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC NORMAL_MQTT_CONNECTION
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("normal_mqtt_connection") == 0) {

		TOPIC_INFO_INFO("info: normal_mqtt_connection\n");

		char hostname[EXTMEM_SIZEOF_NORMAL_MQTT_HOSTNAME];
		int port;

		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_HOSTNAME, hostname, EXTMEM_SIZEOF_NORMAL_MQTT_HOSTNAME);
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_PORT, &port, EXTMEM_SIZEOF_NORMAL_MQTT_PORT);

		string buffer;
		char port_char[10];
		sprintf(port_char, "%d", port);

		buffer+=hostname;
		buffer+=":";
		buffer+=port_char;

		TOPIC_INFO_INFO("settings: normal_mqtt_connection %s\n", buffer.c_str());

		json_object_outcomming["connection"] = picojson::value(buffer);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC BACKUP_MQTT_CONNECTION
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("backup_mqtt_connection") == 0) {

		TOPIC_INFO_INFO("info: backup_mqtt_connection\n");

		char hostname[EXTMEM_SIZEOF_BACKUP_MQTT_HOSTNAME];
		int port;

		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_HOSTNAME, hostname, EXTMEM_SIZEOF_BACKUP_MQTT_HOSTNAME);
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_PORT, &port, EXTMEM_SIZEOF_BACKUP_MQTT_PORT);

		string buffer;
		char port_char[10];
		sprintf(port_char, "%d", port);

		buffer+=hostname;
		buffer+=":";
		buffer+=port_char;

		TOPIC_INFO_INFO("settings: backu_mqtt_connection = %s\n", buffer.c_str());

		json_object_outcomming["connection"] = picojson::value(buffer);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC WIFI_USERNAME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("wifi_ssid") == 0) {

		TOPIC_INFO_INFO("info: wifi_ssid\n");

		char buffer[EXTMEM_SIZEOF_WIFI_SSID];

		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_SSID, buffer, EXTMEM_SIZEOF_WIFI_SSID);

		TOPIC_INFO_INFO("settings: wifi_ssid = %s\n", buffer);

		json_object_outcomming["ssid"] = picojson::value(buffer);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC WIFI_PASSWORD
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("wifi_password") == 0) {

		TOPIC_INFO_INFO("info: wifi_password\n");

		char buffer[EXTMEM_SIZEOF_WIFI_PASSWORD];

		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_PASSWORD, buffer, EXTMEM_SIZEOF_WIFI_PASSWORD);

		TOPIC_INFO_INFO("settings: wifi_password = %s\n", buffer);

		json_object_outcomming["password"] = picojson::value(buffer);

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
