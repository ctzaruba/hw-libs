#include "MQTTCommands.h"

REGISTER_DEBUG(MQTTCommands);

uint32_t 	MQTTCommands::_bin_crc_calculated		= 0;
uint32_t 	MQTTCommands::_bin_crc_received 		= 0;
uint32_t 	MQTTCommands::_part_index_expected		= 0;
uint32_t 	MQTTCommands::_part_index_total			= 0;

Callback<void(worker_result*)>	MQTTCommands::_req_done;
Callback<void()>				MQTTCommands::_blink_function;
Callback<void(time_t)>			MQTTCommands::_restart_function;


size_t 		MQTTCommands::_cmdcount;

worker_result		MQTTCommands::_result;

void MQTTCommands::init(picojson::object* json_outcomming){

	_result.json_out = json_outcomming;

	// https://stackoverflow.com/questions/1898657/result-of-sizeof-on-array-of-structs-in-c
	_cmdcount = sizeof cmd_topics / sizeof cmd_topics[0];

}

void MQTTCommands::process(picojson::value& json_data_incomming, const char* subtopic_incomming){

	__TRACE("callback process\n");

	char* poscmd;

	for(uint32_t i = 0; i<_cmdcount; i++){

		// find requested command in command set
		poscmd = strstr(subtopic_incomming, cmd_topics[i].name);

		// doplnit druhou část
		if(poscmd==NULL){
			continue;
		}

		// restart can match restartbl, so check whole lengths
		if(strlen(poscmd)!=strlen(cmd_topics[i].name)){
			continue;
		}

		__INFO("topic found -> %s\n", cmd_topics[i].name);

		cmd_topics[i].fp(json_data_incomming);

		return;

	}

	__ERROR("unknown topic = %s\n", subtopic_incomming);

	// not found
	_result.rc = ERROR_CODE_UNKNOWN_TOPIC;
	_req_done(&_result);
	return;

}

void MQTTCommands::upload_start(picojson::value& json_data_incomming){

	int rc = 0;
	uint32_t tmp32;

	// check compulsory labels "size", "crc" and "build_id" and "version"
	if(!json_data_incomming.contains("size") ||\
	   !json_data_incomming.contains("crc") ||\
	   !json_data_incomming.contains("build_id") ||\
	   !json_data_incomming.contains("version")){
			_result.rc = ERROR_CODE_MISSING_LABEL;
			_req_done(&_result);
			__ERROR("missing label\n");
			return;
	}

	// check data type in labels
	JSON_CHECK_TYPE_2("size", double);
	JSON_CHECK_TYPE_2("crc", double);
	JSON_CHECK_TYPE_2("build_id", string);
	JSON_CHECK_TYPE_2("version", string);

	bin_state_t tmp_state;
	// erase is in progress and another erase request received
	BinManager::get_state(BIN_COMPONENT_BUFFER, &tmp_state);
	if(tmp_state==BINSTRUCT_STATE_ERASING){
		_result.rc = ERROR_CODE_COMMAND_ERASE_IN_PROGRESS;
		_req_done(&_result);
		__ERROR("erase in progress\n");
		return;
	}

	__INFO("request accepted\n");

	struct_binary tmp_bin;

	BinManager::defaults_struct(&tmp_bin);

	/*
	 * update temporary struct in RAM with given parameters
	 */
	tmp_bin.size	= (uint32_t)round(json_data_incomming.get("size").get<double>());
	tmp_bin.crc		= (uint32_t)round(json_data_incomming.get("crc").get<double>());
	_bin_crc_received	= tmp_bin.crc;

	/*
	 * how many parts binary contains
	 */
	_part_index_total = tmp_bin.size/UPLOAD_BINARY_PART_SIZE;
	if(_part_index_total%UPLOAD_BINARY_PART_SIZE){
		_part_index_total++;
		__DEBUG("upload expects %d parts\n", _part_index_total);
	}

	strncpy(tmp_bin.build_id, json_data_incomming.get("build_id").get<string>().c_str(), BINARY_BUILD_ID_MAX_LENGTH - 1);	// Minus 1, aby byla jistota, ze je strign null terminated.
	strncpy(tmp_bin.version,  json_data_incomming.get("version").get<string>().c_str(), BINARY_VERSION_MAX_LENGTH - 1);		// Minus 1, aby byla jistota, ze je strign null terminated.

	// update optional parameters if given
	if(json_data_incomming.contains("timestamp")){
		JSON_CHECK_TYPE_2("timestamp", double);
		tmp_bin.timestamp = (uint32_t)round(json_data_incomming.get("timestamp").get<double>());
	}

	if(json_data_incomming.contains("usr_version")){
		JSON_CHECK_TYPE_2("usr_version", string);
		strncpy(tmp_bin.usr_version, json_data_incomming.get("usr_version").get<string>().c_str(), BINARY_USR_VERSION_MAX_LENGTH - 1);	// Minus 1, aby byla jistota, ze je strign null terminated.
	}

	if(json_data_incomming.contains("usr_name")){
		JSON_CHECK_TYPE_2("usr_name", string);
		strncpy(tmp_bin.usr_name, json_data_incomming.get("usr_name").get<string>().c_str(), BINARY_USR_NAME_MAX_LENGTH - 1);	// Minus 1, aby byla jistota, ze je strign null terminated.
	}

	BinManager::show_binary(&tmp_bin);

	// bin size is bigger than extmem buffer
	if(tmp_bin.size>EXTMEM_SIZEOF_BUFFER){
		_result.rc = ERROR_CODE_COMMAND_BIN_INVALID;
		_req_done(&_result);
		__ERROR("binary invalid -> too big\n");
		return;
	}

	/*
	 * BINARY UPDATE REQUEST IS VALID FROM NOW
	 */

	/*
	 * Check if buffer binary is different than current one
	 */
	rc = BinManager::compare_build_id(BIN_COMPONENT_BUFFER, &tmp_bin);
	if(rc==0){

		/*
		 * requested and current binary are the same (zero different bytes)
		 * is current binary valid?
		 * If yes, we are sure current binary is ready and it's true duplicity
		 */

		__DEBUG("structs looks to be the same, state check follows\n");

		BinManager::get_state(BIN_COMPONENT_BUFFER, &tmp_state);
		if(tmp_state==BINSTRUCT_STATE_VALID){
			__ERROR("bin duplicity_buffer\n");
			_result.rc = ERROR_CODE_COMMAND_BIN_DUPLICITY_BUFFER;
			_req_done(&_result);
			return;

		// buffer is valid
		} else {

			// there is probably a part of binary in memory, but it's not finished
			Configurator::get_lastpart(&tmp32);
			__WARNING("binary is currently in buffer, but it's not valid yet\n");
			__WARNING("last valid part = %d\n", tmp32);
			BinManager::buffer_set_offset(tmp32*UPLOAD_BINARY_PART_SIZE);
			_part_index_expected	= tmp32;
			_bin_crc_calculated = 0;

			__WARNING("Calculating crc start\n");
			BinManager::calc_partial_crc(tmp32, &_bin_crc_calculated, UPLOAD_BINARY_PART_SIZE);
			__WARNING("Calculating crc end\n");
			 BinManager::set_state(BIN_COMPONENT_BUFFER, BINSTRUCT_STATE_INCOMPLETE);

			BinManager::upload_start();

			(*_result.json_out)["part_required"] = picojson::value((double)_part_index_expected);

			/*
			 * send response
			 */
			__INFO("upload/start: command done\n");
			_result.rc = ERROR_CODE_OK;
			_req_done(&_result);
			return;

		}
	} else {
		__WARNING("requested bin is different than bin in buffer, diff=%d\n", rc);
	}

	__WARNING("upload process continues\n");

	/*
	 * disable flashflag in all cases, from now there can be mess in extmem and integrity of files can be broken
	 */
	rc = Configurator::get_flashflag(&tmp32);
	if(rc){
		__ERROR("error getting flash flag from Configurator rc=%d\n",rc);
	}else if(tmp32){

		__INFO("upload/start: disabling flashflag\n");
		rc = Configurator::set_flashflag(0);
		if(rc != 0){
			_result.rc = ERROR_CODE_EXTMEM_WRITE_ERROR;
			_req_done(&_result);
			return;
		}
	} else {
		__INFO("flashflag wasn't enabled -> OK\n");
	}

	/*
	 * Start erase
	 */
	BinManager::buffer_prepare(&tmp_bin);

	/*
	 * PREPARE ERASE EXTMEM PROCESS
	 */
	_part_index_expected	= 0;
	_bin_crc_calculated 	= 0;

	BinManager::upload_start();
	__INFO("reseting last part\n");
	Configurator::set_lastpart(_part_index_expected);

	/*
	 * send response
	 */
	__INFO("upload/start: command done\n");
	_result.rc = ERROR_CODE_OK;
	_req_done(&_result);
	return;
}

void MQTTCommands::upload_end(picojson::value& json_data_incomming){

	__INFO("upload/end\n");

	/*
	 * CRC check before upload end
	 */
	if(_bin_crc_received==_bin_crc_calculated){
		__INFO("crc OK (received=%d, calculated=%d)\n", _bin_crc_received, _bin_crc_calculated);
	} else {

		// forced stop -> argument = 1 (internally sets buffer to invalid)
		BinManager::upload_stop(1);

		// data are broken and we have no idea where
		// in the next run expect 0th packet again (repeat the whole upload)
		Configurator::set_lastpart(0);

		// clear binary info -> erase will be forced in the next run
		BinManager::defaults_component(BIN_COMPONENT_BUFFER);

		__ERROR("crc ERROR (received=%d, calculated=%d)\n", _bin_crc_received, _bin_crc_calculated);
		_result.rc = ERROR_CODE_COMMAND_CRC_ERROR;
		_req_done(&_result);
		return;
	}

	// legit stop -> argument = 0
	BinManager::upload_stop(0);

	_part_index_expected = 0;

	Configurator::set_lastpart(_part_index_expected);
	__INFO("last part updated to %d\n", _part_index_expected);

	__INFO("sucessfuly ended\n");
	_result.rc = ERROR_CODE_OK;
	_req_done(&_result);
	return;

}

void MQTTCommands::upload_data(picojson::value& json_data_incomming){

	int rc = 0;

	__TRACE("start\n");

	if(!BinManager::upload_running()){
		__ERROR("upload is not in progress\n");
		_result.rc = ERROR_CODE_COMMAND_UPLOAD_NOT_RUNNING;
		_req_done(&_result);
		return;
	}

	// compulsory labels "part", "size", "data", "crc"
	if(!json_data_incomming.contains("part") ||\
	   !json_data_incomming.contains("size") ||\
	   !json_data_incomming.contains("data") ||\
	   !json_data_incomming.contains("crc")){

		BinManager::upload_reset();

		_result.rc = ERROR_CODE_MISSING_LABEL;
		_req_done(&_result);
		return;
	}

	JSON_CHECK_TYPE_2("part", double);
	JSON_CHECK_TYPE_2("size", double);
	JSON_CHECK_TYPE_2("data", string);
	JSON_CHECK_TYPE_2("crc", double);

	uint32_t part_index_received = 0;
	uint32_t part_size = 0;
	uint32_t part_crc_received = 0;
	uint32_t part_crc_calculated = 0;

	part_index_received	= (uint32_t)round(json_data_incomming.get("part").get<double>());
	part_size			= (uint32_t)round(json_data_incomming.get("size").get<double>());

	__DEBUG("part_index = %u/%u\n", part_index_received, _part_index_total);
	__TRACE("part_size before base64 = %d bytes\n", json_data_incomming.get("data").get<string>().size());

	// TODO: #DEFINE VELIKOSTI
	unsigned char decoded_buffer[1024];
	size_t decoded_size;

	if(mbedtls_base64_decode(decoded_buffer, sizeof(decoded_buffer), &decoded_size, (unsigned char*)json_data_incomming.get("data").get<string>().c_str(), json_data_incomming.get("data").get<string>().size()) != 0){

		BinManager::upload_reset();

		_result.rc = ERROR_CODE_GENERAL_ERROR;
		_req_done(&_result);
		return;
	}

	__DEBUG("base64 decode ok, decoded_size = %d ***\n", decoded_size);

	// at first CRC check must be done
	// othrewise part might be invalid and operations with part may be invalid too
	for(uint32_t i=0; i<decoded_size; i++){
		part_crc_calculated^=decoded_buffer[i];
	}

	part_crc_received = (uint32_t)round(json_data_incomming.get("crc").get<double>());
	__DEBUG("part CRC received = 0x%08X, calculated = 0x%08X\n", part_crc_received, part_crc_calculated);

	if(part_crc_received==part_crc_calculated){
		__DEBUG("part CRC OK\n");
	} else {

		BinManager::upload_reset();

		__ERROR("part CRC ERROR - received 0x%08X, calculated 0x%08X\n", part_crc_received, part_crc_calculated);

		_result.rc = ERROR_CODE_COMMAND_CRC_ERROR;
		_req_done(&_result);
		return;
	}

	// check if part is expected
	if(part_index_received!=_part_index_expected){
		// vyhodí chybu o tom, že čeká něco jiného
		(*_result.json_out)["part_required"] = picojson::value((double)_part_index_expected);

		BinManager::upload_reset();

		__ERROR("part #%d is unexpected, required part = %d\n", part_index_received, _part_index_expected);
		_result.rc = ERROR_CODE_COMMAND_UNEXPECTED_PART;
		_req_done(&_result);
		return;
	}

	/*
	 * FROM NOW PART IS CONSIDERED AS VALID
	 */

	BinManager::upload_reset();

	// will be removed in upload/end
	BinManager::set_state(BIN_COMPONENT_BUFFER, BINSTRUCT_STATE_INCOMPLETE);
	BinManager::set_busy(BIN_COMPONENT_BUFFER, true);

	// part is accepted now

	// whole binary CRC update
	// note: XOR is not associative (XOR cannot be undone)
	// so this must be done after part index is verified
	for(uint32_t i=0; i<decoded_size; i++){

		_bin_crc_calculated^=decoded_buffer[i];
	}

	__INFO("receiving part %d of binary, decoded part size %d\n", part_index_received, decoded_size);

	rc = BinManager::write_bin_part((char*)decoded_buffer, decoded_size);
	if(rc){
		_result.rc = ERROR_CODE_EXTMEM_WRITE_ERROR;
		_req_done(&_result);
		return;
	}

	 // check if lastpart is within range
	if(_part_index_expected<(_part_index_total-1)){
		_part_index_expected++;
	} else {
		__ERROR("received more parts than binary has\n", _part_index_total);
		_part_index_expected = 0;
	}

	__INFO("in the next run its expected part %d\n", _part_index_expected);

	// save last part info in case of break connection or power loss
	 if(_part_index_expected%32==0){

		Configurator::set_lastpart(_part_index_expected);
		__INFO("last part updated to %d\n", _part_index_expected);
	 }

	_result.rc = ERROR_CODE_OK;
	_req_done(&_result);
	return;

}

void MQTTCommands::update_start(picojson::value& json_data_incomming){

	bin_component_t component;

	// povinný label "component"
	if((!json_data_incomming.contains("component"))){
		_result.rc = ERROR_CODE_MISSING_LABEL;
		_req_done(&_result);
		return;
	}

	JSON_CHECK_TYPE_2("component", string);

	if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "firmware") == 0){
		component = BIN_COMPONENT_FIRMWARE;
		__INFO("update of component = firmware\n");
	} else if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "bootloader") == 0){
		component = BIN_COMPONENT_BOOTLOADER;
		__INFO("update of component = bootloader\n");
	} else if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "backup") == 0){
		component = BIN_COMPONENT_BACKUP;
		__INFO("update of component = backup\n");
	} else {
		_result.rc = ERROR_CODE_COMMAND_UNKNOWN_COMPONENT;
		_req_done(&_result);
		return;
	}

	/*
	 *	binary validity check
	 * 	no CRC check at this point is required
	 * 	because if binary is valid, CRC check was performed at upload_end
	 * 	doesn't matter if upload was previously or in current program run
	 */

	uint32_t	tmp_size;
	bin_state_t	tmp_state;

	BinManager::get_state(BIN_COMPONENT_BUFFER, &tmp_state);
	if(tmp_state!=BINSTRUCT_STATE_VALID){
		_result.rc = ERROR_CODE_COMMAND_BIN_INVALID;
		_req_done(&_result);
		return;
	}

	// binary has zero size -> missing
	BinManager::get_size(BIN_COMPONENT_BUFFER, &tmp_size);
	if(tmp_size==0){
		_result.rc = ERROR_CODE_COMMAND_BIN_MISSING;
		_req_done(&_result);
		return;
	}

	// compare binary size and destination component size
	switch(component){
	case BIN_COMPONENT_FIRMWARE:

		// bin size is bigger than firmware component
		if(tmp_size>INTMEM_SIZEOF_FIRMWARE){
			_result.rc = ERROR_CODE_COMMAND_BIN_INVALID;
			_req_done(&_result);
			__ERROR("binary invalid -> too big for firmware\n");
			return;
		}

		break;

	case BIN_COMPONENT_BOOTLOADER:

		// bin size is bigger than firmware component
		if(tmp_size>INTMEM_SIZEOF_BOOTLOADER){
			_result.rc = ERROR_CODE_COMMAND_BIN_INVALID;
			_req_done(&_result);
			__ERROR("binary invalid -> too big for bootloader\n");
			return;
		}

		break;

	case BIN_COMPONENT_BACKUP:

		// bin size is bigger than firmware component
		if(tmp_size>EXTMEM_SIZEOF_BACKUP){
			_result.rc = ERROR_CODE_COMMAND_BIN_INVALID;
			_req_done(&_result);
			__ERROR("binary invalid -> too big for backup\n");
			return;
		}

		break;

	}

	__INFO("bin in buffer seems to be OK, update continues\n");

	uint32_t rc = 0;
	uint32_t tmp32 = 0;

	switch(component){
	case BIN_COMPONENT_FIRMWARE:

		__INFO("update - IODA FW\n");

		/*
		 * Check if bin in buffer is the same as bin in firmware
		 */
		rc = BinManager::compare_build_id(BIN_COMPONENT_BUFFER, BIN_COMPONENT_FIRMWARE);
		if(rc==0){

			/*
			 * requested and current binary are the same (zero different bytes)
			 * no need to check firmware validity, because it's running right now -> must be valid
			 * buffer validity is checked at the begin of this method
			 */
			__ERROR("bin duplicity (firmware)\n");
			_result.rc = ERROR_CODE_COMMAND_BIN_DUPLICITY;
			_req_done(&_result);
			return;

		} else {
			__WARNING("requested bin is different than bin in firmware, diff=%d\n", rc);
		}

		/*
		 *  if there is no valid backup and autobackup is disabled, decline fw update
		 */
		rc = Configurator::get_autobackup(&tmp32);
		if(rc){
			__ERROR("autobackup getting failed");
			_result.rc = ERROR_CODE_EXTMEM_READ_ERROR;
			_req_done(&_result);
			return;
		}

		rc = BinManager::get_state(BIN_COMPONENT_BACKUP, &tmp_state);
		if(rc){
			__ERROR("state getting failed");
			_result.rc = ERROR_CODE_EXTMEM_READ_ERROR;
			_req_done(&_result);
			return;
		}

		// autobackup is disabled and backup is not valid -> fw update is declined
		// at first it's necessary to upload valid backup or enable autobackup
		if((!tmp32)&&(tmp_state!=BINSTRUCT_STATE_VALID)){
			__ERROR("invalid backup + disabled autobackup detected\n");
			_result.rc = ERROR_CODE_COMMAND_FIRMWARE_DECLINED;
			_req_done(&_result);
			return;
		}

		/*
		 * for IODA firmware update just enable flashflag and bootloader will do the rest
		 * to start update process Homer must restart this device
		 */
		rc = Configurator::set_flashflag(1);
		if(rc){
			__ERROR("flashflag setting failed");
			_result.rc = ERROR_CODE_EXTMEM_WRITE_ERROR;
			_req_done(&_result);
			return;
		}

		__INFO("update - flashflag enabled\n");
		_result.rc = ERROR_CODE_OK;
		_req_done(&_result);
		return;

		break;

	case BIN_COMPONENT_BOOTLOADER:

		__INFO("ioda bootloader update start\n");

		/*
		 * Check if bin in buffer is the same as bin in bootloader
		 */
		rc = BinManager::compare_build_id(BIN_COMPONENT_BUFFER, BIN_COMPONENT_BOOTLOADER);
		if(rc==0){

			/*
			 * requested and current binary are the same (zero different bytes)
			 * no need to check bootloader validity, because without working bootloader it's not possible to launch this firmware
			 */
			__ERROR("bin duplicity (bootloader)\n");
			_result.rc = ERROR_CODE_COMMAND_BIN_DUPLICITY;
			_req_done(&_result);
			return;

		} else {
			__WARNING("requested bin is different than bin in bootloader, diff=%d\n", rc);
		}

		rc = BinManager::update_component(BIN_COMPONENT_BOOTLOADER);
		if(rc){
			_result.rc = ERROR_CODE_EXTMEM_WRITE_ERROR;
			_req_done(&_result);
			return;
		}

		__INFO("ioda bootloader updated succesfully\n");
		_result.rc = ERROR_CODE_OK;
		_req_done(&_result);
		return;

		break;

	case BIN_COMPONENT_BACKUP:

		/*
		 * Check if bin in buffer is the same as bin in backup
		 */
		rc = BinManager::compare_build_id(BIN_COMPONENT_BUFFER, BIN_COMPONENT_BACKUP);
		if(rc==0){

			/*
			 * requested and current binary are the same (zero different bytes)
			 * check validity of backup
			 * if it's valid, binaires are duplicate and buffer is valid
			 */
			BinManager::get_state(BIN_COMPONENT_BACKUP, &tmp_state);
			if(tmp_state==BINSTRUCT_STATE_VALID){
				__ERROR("bin duplicity (backup)\n");
				_result.rc = ERROR_CODE_COMMAND_BIN_DUPLICITY;
				_req_done(&_result);
				return;
			} else {
				__WARNING("binary is currently in backup, but it's invalid\n");
			}

		} else {
			__WARNING("requested bin is different than bin in backup, diff=%d\n", rc);
		}

		__INFO("update: ioda BACKUP update start\n");
		rc = BinManager::update_component(BIN_COMPONENT_BACKUP);
		if(rc){
			_result.rc = ERROR_CODE_EXTMEM_WRITE_ERROR;
			_req_done(&_result);
			return;
		}

		__INFO("ioda BACKUP updated succesfully\n");
		_result.rc = ERROR_CODE_OK;
		_req_done(&_result);
		return;

		break;

	}

}

void MQTTCommands::system_restart(picojson::value& json_data_incomming){

	UNUSED(json_data_incomming);

	__INFO("system/restart\n");

	_result.rc = ERROR_CODE_OK;
	_req_done(&_result);
	// NO RETURN

	// restart in 1 second
	if(_restart_function){
		_restart_function(1);
	}
	//ByzanceCore::restart(1);

	return;

}

void MQTTCommands::system_ping(picojson::value& json_data_incomming){

	UNUSED(json_data_incomming);

	__INFO("system/ping\n");

	_result.rc = ERROR_CODE_OK;
	_req_done(&_result);
	return;
}

void MQTTCommands::system_blink(picojson::value& json_data_incomming){

	UNUSED(json_data_incomming);

	__INFO("system/blink\n");
	if(_blink_function){
		_blink_function.call();
	}
	// blink only if byzance thread controls the led module
	/*		if(ByzanceCore::led_core_controlled()){

		// disable automatic blinking
	Byzance::led_module(false);

		// do the led blink sequence
		LedModule::set(LED_COLOR_RED);
		ThisThread::sleep_for(200);
		LedModule::set(LED_COLOR_GREEN);
		ThisThread::sleep_for(200);
		LedModule::set(LED_COLOR_BLUE);
		ThisThread::sleep_for(200);

		// enable automatic led blinking
		Byzance::led_module(true);

		_result.rc = ERROR_CODE_OK;

	} else {
		__WARNING("led module is not controlled by Byzance\n");
		_result.rc = ERROR_CODE_LED_ERROR;
	}
*/
	_result.rc = ERROR_CODE_OK;
	_req_done(&_result);
	return;

}

void MQTTCommands::attach_done(void (*function)(worker_result*)) {
	__TRACE("attaching done interrupt\n");
	_req_done = callback(function);
}

void MQTTCommands::attach_blink(Callback< void()> func) {
	__TRACE("attaching blink function\n");
	_blink_function = callback(func);
}

void MQTTCommands::attach_restart(Callback<void(time_t)> func) {
	__TRACE("attaching restart function\n");
	_restart_function = callback(func);
}
