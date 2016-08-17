#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)

#include "DeviceG2Info.h"

void DeviceG2Info::process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming){

	ByzanceLogger::info("INFO CALLBACK\n");

	/*****************************************************
	 *
	 *     TOPIC FIRMWARE
	 *
	 *****************************************************/
	if (subtopic_incomming.compare("firmware") == 0) {
		char buffer[100];

		ByzanceLogger::log("matched topic info/firmware\n");

		json_object_outcomming["status"] = picojson::value("ok");
		sprintf(buffer, "%s: %u.%u.%u", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_SUBMINOR);
		json_object_outcomming["version_core"] = picojson::value(buffer);
		sprintf(buffer,"%10s: %d.%d.%d;\n", (char*)BYZANCE_LIB_NAME, (unsigned int)BYZANCE_LIB_VERSION_MAJOR, (unsigned int)BYZANCE_LIB_VERSION_MINOR, (unsigned int)BYZANCE_LIB_VERSION_SUBMINOR);
		json_object_outcomming["version_lib"] = picojson::value(buffer);
		json_object_outcomming["version_mbed"] = picojson::value(TOSTRING(MBED_LIBRARY_VERSION));
		json_object_outcomming["build_id"] = picojson::value(TOSTRING(__BUILD_ID__));
		json_object_outcomming["build_datetime"] = picojson::value("some value");

	/*****************************************************
	 *
	 *     TOPIC BOOTLOADER
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("bootloader") == 0) {

		char buffer[100];

		ByzanceLogger::log("matched topic info/bootloader\n");

		json_object_outcomming["status"] = picojson::value("ok");

		// determine bootloader version
		char bootloader_version[4];
		//Byzance::_intmem->read_data(INTPART_CONFIG, INTMEM_OFFSET_BOOTLOADER_VERSION, bootloader_version, INTMEM_SIZEOF_BOOTLOADER_VERSION);
		sprintf(buffer, "%c: %u.%u.%u", (char)bootloader_version[0], (unsigned int)bootloader_version[1], (unsigned int)bootloader_version[2], (unsigned int)bootloader_version[3]);
		json_object_outcomming["version_core"] = picojson::value(buffer);

		json_object_outcomming["version_mbed"] = picojson::value(TOSTRING(MBED_LIBRARY_VERSION));

		// determine bootloader build id
		char bootloader_build_id[EXTMEM_SIZEOF_BOOTLOADER_BUILD_ID];
		//Byzance::_intmem->read_data(INTMEM_CONFIG, INTMEM_OFFSET_BOOTLOADER_BUILD_ID, bootloader_build_id, INTMEM_SIZEOF_BOOTLOADER_BUILD_ID);
		json_object_outcomming["build_id"] = picojson::value(bootloader_build_id);

		json_object_outcomming["build_datetime"] = picojson::value("not implemented yet");

	/*****************************************************
	 *
	 *     TOPIC DATETIME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("datetime") == 0) {

		ByzanceLogger::log("matched topic info/datetime\n");

		time_t timestamp;

		/*
		 * TODO: na device to nefunguje
		 */
		//time(&timestamp);

		ByzanceLogger::log("requesting timestamp = %u\n", (unsigned int)timestamp);

		json_object_outcomming["status"] = picojson::value("ok");
		json_object_outcomming["datetime"] = picojson::value((double)timestamp);

	/*****************************************************
	 *
	 *     TOPIC STATE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("state") == 0) {

		ByzanceLogger::log("matched topic info/state\n");

		json_object_outcomming["status"] = picojson::value("ok");
		json_object_outcomming["state"] = picojson::value("running");

	/*****************************************************
	 *
	 *     TOPIC NORMAL_MQTT_CONNECTION
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("normal_mqtt_connection") == 0) {

		json_object_outcomming["status"] = picojson::value("ok");
		json_object_outcomming["connection"] = picojson::value("todo");

	/*****************************************************
	 *
	 *     TOPIC BACKUP_MQTT_CONNECTION
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("backup_mqtt_connection") == 0) {

		json_object_outcomming["status"] = picojson::value("ok");
		json_object_outcomming["connection"] = picojson::value("todo");

	/*****************************************************
	 *
	 *     TOPIC WIFI_USERNAME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("wifi_username") == 0) {

		json_object_outcomming["status"] = picojson::value("ok");
		json_object_outcomming["username"] = picojson::value("todo");

	/*****************************************************
	 *
	 *     TOPIC WIFI_PASSWORD
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("wifi_password") == 0) {

		json_object_outcomming["status"] = picojson::value("ok");
		json_object_outcomming["password"] = picojson::value("todo");

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {
		// unknown subtopic
		ByzanceLogger::error("ERROR unknown subtopic in info\n");
		json_object_outcomming["status"] = picojson::value("error");
		json_object_outcomming["error"] = picojson::value("unknown subtopic");
	}

}

#endif
