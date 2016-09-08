#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2Info.h"

char YodaG2Info::process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming, ExtMem* extmem){

	ByzanceLogger::info("INFO CALLBACK\n");

	/*****************************************************
	 *
	 *     TOPIC FIRMWARE
	 *
	 *****************************************************/
	if (subtopic_incomming.compare("firmware") == 0) {
		char buffer[100];

		ByzanceLogger::log("matched topic info/firmware\n");

		sprintf(buffer, "%s: %u.%u.%u", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_SUBMINOR);
		json_object_outcomming["version_core"] = picojson::value(buffer);
		sprintf(buffer,"%s: %d.%d.%d", (char*)BYZANCE_LIB_NAME, (unsigned int)BYZANCE_LIB_VERSION_MAJOR, (unsigned int)BYZANCE_LIB_VERSION_MINOR, (unsigned int)BYZANCE_LIB_VERSION_SUBMINOR);
		json_object_outcomming["version_lib"] = picojson::value(buffer);
		json_object_outcomming["version_mbed"] = picojson::value(TOSTRING(MBED_LIBRARY_VERSION));
		json_object_outcomming["build_id"] = picojson::value(TOSTRING(__BUILD_ID__));
		sprintf(buffer, "some value");
		json_object_outcomming["build_datetime"] = picojson::value(buffer);

		return INFO_OK;

	/*****************************************************
	 *
	 *     TOPIC BOOTLOADER
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("bootloader") == 0) {

		char buffer[100];

		ByzanceLogger::log("matched topic info/bootloader\n");

		// determine bootloader version
		char bootloader_version[4];
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_VERSION, bootloader_version, EXTMEM_SIZEOF_BOOTLOADER_VERSION);
		sprintf(buffer, "%c: %u.%u.%u", (char)bootloader_version[0], (unsigned int)bootloader_version[1], (unsigned int)bootloader_version[2], (unsigned int)bootloader_version[3]);
		json_object_outcomming["version_core"] = picojson::value(buffer);

		json_object_outcomming["version_mbed"] = picojson::value(TOSTRING(MBED_LIBRARY_VERSION));

		// determine bootloader build id
		char bootloader_build_id[EXTMEM_SIZEOF_BOOTLOADER_BUILD_ID];
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_BUILD_ID, bootloader_build_id, EXTMEM_SIZEOF_BOOTLOADER_BUILD_ID);
		json_object_outcomming["build_id"] = picojson::value(bootloader_build_id);

		json_object_outcomming["build_datetime"] = picojson::value("not implemented yet");

		return INFO_OK;

	/*****************************************************
	 *
	 *     TOPIC DATETIME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("datetime") == 0) {

		ByzanceLogger::log("matched topic info/datetime\n");

		time_t timestamp;
		time(&timestamp);

		ByzanceLogger::log("requesting timestamp = %u\n", (unsigned int)timestamp);

		json_object_outcomming["datetime"] = picojson::value((double)timestamp);

		return INFO_OK;

	/*****************************************************
	 *
	 *     TOPIC DEVICE_COUNTER
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("device_counter") == 0) {

		ByzanceLogger::log("matched topic info/device_counter\n");
		//ByzanceLogger::log("requesting device_counter = %u", (unsigned int)Byzance::_pBus->get_dev_list()->list_length());

		//json_object_outcomming["device_counter"] = picojson::value((double)(Byzance::_pBus->get_dev_list()->list_length()));

		return INFO_OK;

	/*****************************************************
	 *
	 *     TOPIC AUTOBACKUP
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("autobackup") == 0) {
		uint32_t autobackup;

		ByzanceLogger::log("matched topic info/autobackup\n");

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &autobackup, EXTMEM_SIZEOF_AUTOBACKUP);

		if(autobackup){
			ByzanceLogger::log("Requesting autobackup = true\n");
			json_object_outcomming["autobackup"] = picojson::value(true);
		} else {
			ByzanceLogger::log("Requesting autobackup = false\n");
			json_object_outcomming["autobackup"] = picojson::value(false);
		}

		return INFO_OK;

	/*****************************************************
	 *
	 *     TOPIC STATE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("state") == 0) {

		ByzanceLogger::log("matched topic info/state\n");

		json_object_outcomming["state"] = picojson::value("running");

		return INFO_OK;

	/*****************************************************
	 *
	 *     TOPIC MQTT_DEBUG
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("mqtt_debug") == 0) {

		ByzanceLogger::log("matched topic info/mqtt_debug\n");

		uint32_t mqtt_debug = 0;

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_DEBUG, &mqtt_debug, EXTMEM_SIZEOF_MQTT_DEBUG);

		ByzanceLogger::log("Requesting mqtt_debug = %u\n", mqtt_debug);

		json_object_outcomming["mqtt_debug"] = picojson::value((double)mqtt_debug);

		return INFO_OK;

	/*****************************************************
	 *
	 *     TOPIC MQTT_DEBUG_LEVEL
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("mqtt_debug_level") == 0) {

		ByzanceLogger::log("matched topic info/mqtt_debug_level\n");

		uint32_t mqtt_debug_level = 0;

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_DEBUG_LEVEL, &mqtt_debug_level, EXTMEM_SIZEOF_MQTT_DEBUG_LEVEL);

		ByzanceLogger::log("Requesting mqtt_debug_level = %d\n", (int)mqtt_debug_level);

		json_object_outcomming["mqtt_debug"] = picojson::value((double)mqtt_debug_level);

		return INFO_OK;

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {
		return INFO_UNKNOWN_SUBTOPIC;
	}

}

#endif
