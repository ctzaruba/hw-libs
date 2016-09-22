#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2Info.h"

ExtMem *YodaG2Info::_extmem;

void YodaG2Info::init(ExtMem *extmem){
	_extmem = extmem;
}

uint32_t YodaG2Info::process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming){

	UNUSED(json_data_incomming);

	ByzanceLogger::info("info: callback\n");

	/*****************************************************
	 *
	 *     TOPIC TARGET
	 *
	 *****************************************************/
	if (subtopic_incomming.compare("target") == 0) {

		ByzanceLogger::info("info: target\n");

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

		ByzanceLogger::info("info: firmware\n");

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

		ByzanceLogger::info("info: bootloader\n");

		// determine bootloader version
		char bootloader_version[4];
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_VERSION, bootloader_version, EXTMEM_SIZEOF_BOOTLOADER_VERSION);
		sprintf(buffer, "%c%u.%u.%u", (char)bootloader_version[0], (unsigned int)bootloader_version[1], (unsigned int)bootloader_version[2], (unsigned int)bootloader_version[3]);
		json_object_outcomming["version_core"] = picojson::value(buffer);

		json_object_outcomming["version_mbed"] = picojson::value(TOSTRING(MBED_LIBRARY_VERSION));

		// determine bootloader build id
		char bootloader_build_id[EXTMEM_SIZEOF_BOOTLOADER_BUILD_ID];
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_BUILD_ID, bootloader_build_id, EXTMEM_SIZEOF_BOOTLOADER_BUILD_ID);
		json_object_outcomming["build_id"] = picojson::value(bootloader_build_id);

		uint32_t bootloader_timestamp;
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_BUILD_TIMESTAMP, &bootloader_timestamp, EXTMEM_SIZEOF_BOOTLOADER_BUILD_TIMESTAMP);

		json_object_outcomming["build_datetime"] = picojson::value((double)bootloader_timestamp);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC DATETIME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("datetime") == 0) {

		ByzanceLogger::info("info: datetime\n");

		time_t timestamp;
		time(&timestamp);

		ByzanceLogger::debug("info: timestamp = %u\n", (unsigned int)timestamp);

		json_object_outcomming["datetime"] = picojson::value((double)timestamp);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC DEVICE_COUNTER
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("device_counter") == 0) {

		ByzanceLogger::info("info: device_counter\n");

		ByzanceLogger::debug("info: device_counter = %u\n", (unsigned int)DevList::list_length());

		json_object_outcomming["device_counter"] = picojson::value((double)(DevList::list_length()));

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC AUTOBACKUP
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("autobackup") == 0) {
		uint32_t autobackup;

		ByzanceLogger::info("info: autobackup\n");

		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &autobackup, EXTMEM_SIZEOF_AUTOBACKUP);

		if(autobackup){
			ByzanceLogger::debug("info: autobackup = true\n");
			json_object_outcomming["autobackup"] = picojson::value(true);
		} else {
			ByzanceLogger::debug("info: autobackup = false\n");
			json_object_outcomming["autobackup"] = picojson::value(false);
		}

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC STATE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("state") == 0) {

		ByzanceLogger::info("info: state\n");

		json_object_outcomming["state"] = picojson::value("running");

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC MQTT_DEBUG
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("mqtt_debug") == 0) {

		ByzanceLogger::info("info: mqtt_debug\n");

		uint32_t mqtt_debug = 0;

		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_DEBUG, &mqtt_debug, EXTMEM_SIZEOF_MQTT_DEBUG);

		ByzanceLogger::debug("info: mqtt_debug = %u\n", mqtt_debug);

		json_object_outcomming["mqtt_debug"] = picojson::value((double)mqtt_debug);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC MQTT_DEBUG_LEVEL
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("mqtt_debug_level") == 0) {

		ByzanceLogger::info("info: mqtt_debug_level\n");

		uint32_t mqtt_debug_level = 0;

		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_DEBUG_LEVEL, &mqtt_debug_level, EXTMEM_SIZEOF_MQTT_DEBUG_LEVEL);

		ByzanceLogger::debug("info: mqtt_debug_level = %d\n", (int)mqtt_debug_level);

		json_object_outcomming["mqtt_debug"] = picojson::value((double)mqtt_debug_level);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC NORMAL_MQTT_CONNECTION
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("normal_mqtt_connection") == 0) {

		ByzanceLogger::info("info: normal_mqtt_connection\n");

		char hostname[EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_HOSTNAME];
		int port;

		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_HOSTNAME, hostname, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_HOSTNAME);
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PORT, &port, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PORT);

		string buffer;
		char port_char[10];
		sprintf(port_char, "%d", port);

		buffer+=hostname;
		buffer+=":";
		buffer+=port_char;

		ByzanceLogger::info("settings: normal_mqtt_connection %s\n", buffer.c_str());

		json_object_outcomming["connection"] = picojson::value(buffer);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC BACKUP_MQTT_CONNECTION
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("backup_mqtt_connection") == 0) {

		ByzanceLogger::info("info: backup_mqtt_connection\n");

		char hostname[EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_HOSTNAME];
		int port;

		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_HOSTNAME, hostname, EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_HOSTNAME);
		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_PORT, &port, EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_PORT);

		string buffer;
		char port_char[10];
		sprintf(port_char, "%d", port);

		buffer+=hostname;
		buffer+=":";
		buffer+=port_char;

		ByzanceLogger::info("settings: backu_mqtt_connection = %s\n", buffer.c_str());

		json_object_outcomming["connection"] = picojson::value(buffer);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC WIFI_USERNAME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("wifi_ssid") == 0) {

		ByzanceLogger::info("info: wifi_ssid\n");

		char buffer[EXTMEM_SIZEOF_WIFI_SSID];

		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_SSID, buffer, EXTMEM_SIZEOF_WIFI_SSID);

		ByzanceLogger::info("settings: wifi_ssid = %s\n", buffer);

		json_object_outcomming["ssid"] = picojson::value(buffer);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC WIFI_USERNAME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("wifi_username") == 0) {

		ByzanceLogger::info("info: wifi_username\n");

		char buffer[EXTMEM_SIZEOF_WIFI_USERNAME];

		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_USERNAME, buffer, EXTMEM_SIZEOF_WIFI_USERNAME);

		ByzanceLogger::info("settings: wifi_username = %s\n", buffer);

		json_object_outcomming["username"] = picojson::value(buffer);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC WIFI_PASSWORD
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("wifi_password") == 0) {

		ByzanceLogger::info("info: wifi_password\n");

		char buffer[EXTMEM_SIZEOF_WIFI_USERNAME];

		_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_PASSWORD, buffer, EXTMEM_SIZEOF_WIFI_PASSWORD);

		ByzanceLogger::info("settings: wifi_password = %s\n", buffer);

		json_object_outcomming["password"] = picojson::value(buffer);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {

		ByzanceLogger::error("info: unknown subtopic\n");
		return ERROR_CODE_UNKNOWN_TOPIC;
	}

	ByzanceLogger::error("info: general error\n");
	return ERROR_CODE_GENERAL_ERROR;

}

#endif
