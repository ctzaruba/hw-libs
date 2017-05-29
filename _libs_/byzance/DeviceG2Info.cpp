#if defined(TARGET_BYZANCE_WRLSKITG2) || \
    defined(TARGET_BYZANCE_BUSKITG2)

#include "DeviceG2Info.h"
#include "byzance_extern_declaration.h"


IntMem *DeviceG2Info::_intmem;
Sender *DeviceG2Info::_sender;

picojson::object*	DeviceG2Info::_json_outcomming;

struct_config_device*	DeviceG2Info::_config;

Callback<void(worker_result*)>	DeviceG2Info::_req_done;

void DeviceG2Info::init(picojson::object* json_outcomming, struct_config_device *config, IntMem* intmem, Sender *sender){

	_json_outcomming	= json_outcomming;
	_config 			= config;
	_intmem				= intmem;
	_sender				= sender;
}

uint32_t DeviceG2Info::process(picojson::value& json_data_incomming, string& subtopic_incomming){

	UNUSED(json_data_incomming);

	TOPIC_INFO_TRACE("info: callback\n");

	/*****************************************************
	 *
	 *     TOPIC TARGET
	 *
	 *****************************************************/
	if (subtopic_incomming.compare("target") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting target\n");

		#if defined(TARGET_BYZANCE_WRLSKITG2)
			(*_json_outcomming)["target"] = picojson::value("BYZANCE_WRLSKITG2");
			TOPIC_INFO_INFO("info: target = %s\n", "BYZANCE_WRLSKITG2");

		#elif defined(TARGET_BYZANCE_BUSKITG2)
			(*_json_outcomming)["target"] = picojson::value("BYZANCE_BUSKITG2");
			TOPIC_INFO_INFO("info: target = %s\n", "BYZANCE_BUSKITG2");

		#else
			#error "Unknown target in DeviceG2Info.cpp";
		#endif

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC CPULOAD
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("cpuload") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting cpuload\n");

		(*_json_outcomming)["cpuload"] = picojson::value((double)ByzanceCore::cpu_load);
		TOPIC_INFO_INFO("info: cpuload = %u\n", ByzanceCore::cpu_load);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC VERSION
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("version") == 0) {

		char buffer[100];
		string component;
		struct_binary tmp_bin;

		TOPIC_INFO_TRACE("info: homer is requesting component version\n");

		// copy from JSON label to string
		component.assign(json_data_incomming.get("component").get<string>());
		// copy component to response JSON
		(*_json_outcomming)["component"] = picojson::value(component.c_str());

		// load corresponding component info from extmem
		if(strcmp(component.c_str(), "firmware")==0){
			TOPIC_INFO_INFO("info: version: component FIRMWARE\n");

			// todo zahodit nasledujici a nacitat z intmem
			tmp_bin.version_name	= BYZANCE_NAME;
			tmp_bin.version_major	= BYZANCE_VERSION_MAJOR;
			tmp_bin.version_minor	= BYZANCE_VERSION_MINOR;
			tmp_bin.version_patch	= BYZANCE_VERSION_PATCH;

			// build id is real
			strcpy(tmp_bin.build_id, get_byzance_build_id());

		} else if(strcmp(component.c_str(), "bootloader")==0){

			TOPIC_INFO_INFO("info: version: component BOOTLOADER\n");

			_intmem->read_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_BOOTLOADER, &tmp_bin, sizeof(struct_binary));

		} else if(strcmp(component.c_str(), "backup")==0){
			TOPIC_INFO_INFO("info: version: component BACKUP\n");

			_intmem->read_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_BACKUP, &tmp_bin, sizeof(struct_binary));

		} else {
			TOPIC_INFO_ERROR("info: version: UNKNOWN COMPONENT label\n");
			return ERROR_CODE_UNKNOWN_LABEL;
		}

		// fake rest of the values
		tmp_bin.crc = 0;
		tmp_bin.size = 0;
		tmp_bin.timestamp = 0;
		strcpy(tmp_bin.name, "UNKNOWN");

		sprintf(buffer, "%c%u.%u.%u", (char)tmp_bin.version_name, (unsigned int)tmp_bin.version_major, (unsigned int)tmp_bin.version_minor, (unsigned int)tmp_bin.version_patch);
		(*_json_outcomming)["version"] = picojson::value(buffer);
		TOPIC_INFO_INFO("info: version: version = %s\n", buffer);

		(*_json_outcomming)["size"] = picojson::value((double)tmp_bin.size);
		TOPIC_INFO_INFO("info: version: size = %d\n", tmp_bin.size);

		(*_json_outcomming)["crc"] = picojson::value((double)tmp_bin.crc);
		TOPIC_INFO_INFO("info: version: crc = 0x%08X\n", tmp_bin.crc);

		(*_json_outcomming)["timestamp"] = picojson::value((double)tmp_bin.timestamp);
		TOPIC_INFO_INFO("info: version: timestamp = %d\n", tmp_bin.timestamp);

		(*_json_outcomming)["build_id"] = picojson::value(tmp_bin.build_id);
		TOPIC_INFO_INFO("info: version: build_id = %s\n", tmp_bin.build_id);

		(*_json_outcomming)["name"] = picojson::value(tmp_bin.name);
		TOPIC_INFO_INFO("info: version: name = %s\n", tmp_bin.name);

		/*
		 * původní
		 *
		sprintf(buffer, "%s: %u.%u.%u", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
		(*_json_outcomming)["version_core"] = picojson::value(buffer);
		TOPIC_INFO_INFO("info: firmware: version_core = %s\n", buffer);

		sprintf(buffer,"%d.%d.%d", (unsigned int)MBED_MAJOR_VERSION, (unsigned int)MBED_MINOR_VERSION, (unsigned int)MBED_PATCH_VERSION);
		(*_json_outcomming)["version_mbed"] = picojson::value(buffer);
		TOPIC_INFO_INFO("info: firmware: version_mbed = %s\n", buffer);

		(*_json_outcomming)["build_id"] = picojson::value(get_byzance_build_id());
		TOPIC_INFO_INFO("info: firmware: build_id = %s\n", get_byzance_build_id());

		struct tm tmp_time;
		tmp_time.tm_year	= __BUILD_YEAR_LEN4__ - 1900;	// years since 1900
		tmp_time.tm_mon		= __BUILD_MONTH__ - 1; 			// months since January 0-11
		tmp_time.tm_mday	= __BUILD_DAY__;
		tmp_time.tm_hour	= __BUILD_HOUR__;
		tmp_time.tm_min		= __BUILD_MINUTE__;
		tmp_time.tm_sec		= __BUILD_SECOND__;

		time_t unix_timestamp = mktime(&tmp_time);
		(*_json_outcomming)["build_datetime"] = picojson::value((double)unix_timestamp);
		TOPIC_INFO_INFO("info: firmware: build_datetime = %u\n", unix_timestamp);
		*/

		return ERROR_CODE_OK;

#ifdef ZAHODIT
	/*****************************************************
	 *
	 *     TOPIC BOOTLOADER
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("bootloader") == 0) {
		char buffer[100];
		TOPIC_INFO_TRACE("info: homer is requesting bootloader\n");

		// determine bootloader version
		char bootloader_version[4];
		IntMem::read_data(INTPART_CONFIG, INTMEM_OFFSET_BOOTLOADER_VERSION, bootloader_version, INTMEM_SIZEOF_BOOTLOADER_VERSION);
		sprintf(buffer, "%u.%u.%u", (unsigned int)bootloader_version[1], (unsigned int)bootloader_version[2], (unsigned int)bootloader_version[3]);
		(*_json_outcomming)["version"] = picojson::value(buffer);
		TOPIC_INFO_INFO("info: bootloader: version = %s\n", buffer);

		return ERROR_CODE_OK;
#endif

	/*****************************************************
	 *
	 *     TOPIC BACKUP
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("backup") == 0) {

		return ERROR_CODE_GENERAL_ERROR;

	/*****************************************************
	 *
	 *     TOPIC MEMSIZE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("memsize") == 0) {

		TOPIC_INFO_TRACE("info: memsize\n");

		// maximální velikost bootloaderu v bytech
		(*_json_outcomming)["bootloader"] = picojson::value((double)MEMSIZE_BOOTLOADER);
		TOPIC_INFO_INFO("info: memsize: bootloader = %d\n", MEMSIZE_BOOTLOADER);

		// maximální velikost firmware v bytech
		(*_json_outcomming)["firmware"] = picojson::value((double)MEMSIZE_FIRMWARE);
		TOPIC_INFO_INFO("info: memsize: firmware = %d\n", MEMSIZE_FIRMWARE);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC DATETIME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("datetime") == 0) {

		TOPIC_INFO_INFO("info: datetime\n");

		time_t timestamp = 0;
		time(&timestamp);

		(*_json_outcomming)["datetime"] = picojson::value((double)timestamp);
		TOPIC_INFO_INFO("info: timestamp = %u\n", (unsigned int)timestamp);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC UPTIME
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("uptime") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting uptime\n");

		(*_json_outcomming)["uptime"] = picojson::value((double)ByzanceCore::uptime);
		TOPIC_INFO_INFO("info: uptime = %u\n", (unsigned int)ByzanceCore::uptime);

		return ERROR_CODE_OK;

	/*****************************************************
	 *
	 *     TOPIC STATE
	 *
	 *****************************************************/
	} else if (subtopic_incomming.compare("state") == 0) {

		TOPIC_INFO_TRACE("info: homer is requesting state\n");

		switch(ByzanceCore::state){
		case STATE_RUNNING:
			(*_json_outcomming)["state"] = picojson::value("running");
			TOPIC_INFO_INFO("info: state = %s\n", "running");
			break;
		case STATE_BUFFER_ERASE:
			(*_json_outcomming)["state"] = picojson::value("erase");
			TOPIC_INFO_INFO("info: state = %s\n", "erase");
			break;
		case STATE_BUFFER_UPLOAD:
			(*_json_outcomming)["state"] = picojson::value("upload");
			TOPIC_INFO_INFO("info: state = %s\n", "upload");
			break;
		default:
			(*_json_outcomming)["state"] = picojson::value("unknown");
			TOPIC_INFO_INFO("info: state = %s\n", "unknown");
		}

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

#endif /* TARGETS DEFINED */
