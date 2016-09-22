#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)

#include "DeviceG2Info.h"

IntMem *DeviceG2Info::_intmem;
Sender *DeviceG2Info::_sender;

void DeviceG2Info::init(IntMem* intmem, Sender *sender){
	DeviceG2Info::_intmem = intmem;
	DeviceG2Info::_sender = sender;
}

uint32_t DeviceG2Info::process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming){

	UNUSED(json_data_incomming);

	ByzanceLogger::info("info: callback\n");

	/*****************************************************
	 *
	 *     TOPIC TARGET
	 *
	 *****************************************************/
	if (subtopic_incomming.compare("target") == 0) {

		ByzanceLogger::info("info: target\n");

		#if defined(TARGET_BYZANCE_WRLSKITG2)
		json_object_outcomming["target"] = picojson::value("BYZANCE_WRLSKITG2");
		#elif defined(TARGET_BYZANCE_BUSKITG2)
		json_object_outcomming["target"] = picojson::value("BYZANCE_BUSKITG2");
		#else
		#error "Unknown target in DeviceG2Info.cpp";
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
		IntMem::read_data(INTPART_CONFIG, INTMEM_OFFSET_BOOTLOADER_VERSION, bootloader_version, INTMEM_SIZEOF_BOOTLOADER_VERSION);
		sprintf(buffer, "%c%u.%u.%u", (char)bootloader_version[0], (unsigned int)bootloader_version[1], (unsigned int)bootloader_version[2], (unsigned int)bootloader_version[3]);
		json_object_outcomming["version_core"] = picojson::value(buffer);

		json_object_outcomming["version_mbed"] = picojson::value(TOSTRING(MBED_LIBRARY_VERSION));

		// determine bootloader build id
		char bootloader_build_id[EXTMEM_SIZEOF_BOOTLOADER_BUILD_ID];
		IntMem::read_data(INTPART_CONFIG, INTMEM_OFFSET_BOOTLOADER_BUILD_ID, bootloader_build_id, INTMEM_SIZEOF_BOOTLOADER_BUILD_ID);
		json_object_outcomming["build_id"] = picojson::value(bootloader_build_id);

		uint32_t bootloader_timestamp;
		IntMem::read_data(INTPART_CONFIG, INTMEM_OFFSET_BOOTLOADER_BUILD_TIMESTAMP, &bootloader_timestamp, INTMEM_SIZEOF_BOOTLOADER_BUILD_TIMESTAMP);

		json_object_outcomming["build_datetime"] = picojson::value((double)bootloader_timestamp);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC DATETIME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("datetime") == 0) {

		ByzanceLogger::info("info: datetime\n");

		time_t timestamp = 0;

		/*
		 * TODO: na device to nefunguje
		 */
		//time(&timestamp);

		ByzanceLogger::info("info: timestamp = %u\n", (unsigned int)timestamp);

		json_object_outcomming["datetime"] = picojson::value((double)timestamp);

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
