#include "MQTTCommands.h"

ExtMem*		MQTTCommands::_extmem;
IntMem*		MQTTCommands::_intmem;

uint32_t 	MQTTCommands::_bin_crc_calculated		= 0;
uint32_t 	MQTTCommands::_bin_crc_received 		= 0;
uint32_t 	MQTTCommands::_part_index_expected		= 0;
uint32_t 	MQTTCommands::_bin_size_written			= 0;

Callback<void(worker_result*)>	MQTTCommands::_req_done;

picojson::object*	MQTTCommands::_json_outcomming;
Timer 				MQTTCommands::_timer_upload;

void MQTTCommands::init(picojson::object* json_outcomming, ExtMem *ext_mem, IntMem *int_mem){

	_json_outcomming = json_outcomming;

	_extmem = ext_mem;
	_intmem = int_mem;

}

void MQTTCommands::process(picojson::value& json_data_incomming, string& subtopic_incomming){

	TOPIC_COMMANDS_TRACE("commands: callback\n");

	string subtopic0;
	string subtopic1;
	char rc = 0;

	/*
	 * result struct
	 */
	worker_result result;
	string topic_out;
	topic_out.assign("command_out/");
	topic_out.append(subtopic_incomming);
	result.topic = &topic_out;
	result.json_out	= _json_outcomming;

	 // vložím od ochozího jsonu stejný mid, jako je příchozí mid
	(*_json_outcomming)["mid"] = picojson::value(json_data_incomming.get("mid").get<string>().c_str());

	// rozparsuje nultý a první level subtopicu
	get_subpart(subtopic_incomming.c_str(), subtopic0, 0, '/');
	get_subpart(subtopic_incomming.c_str(), subtopic1, 1, '/');

	/*****************************************************
	 *
	 *     TOPIC UPLOAD
	 *
	 *****************************************************/
	if (subtopic0.compare("upload") == 0) {

		/*****************************************************
		 *     UPLOAD -> START
		 *****************************************************/
		if (subtopic1.compare("start") == 0) {

			// check compulsory labels "size", "crc" and "buildId" and "version"
			if(!json_data_incomming.contains("size") || !json_data_incomming.contains("crc") || !json_data_incomming.contains("build_id") || !json_data_incomming.contains("version")){

				TOPIC_COMMANDS_ERROR("commands: start: missing label 'size' or 'crc' or 'build_id' or 'version'\n");
				result.rc = ERROR_CODE_MISSING_LABEL;
				_req_done(&result);
				return;
			}

			bin_state_t tmp_state;
			// erase is in progress and another erase request received
			BinManager::get_state(BIN_COMPONENT_BUFFER, &tmp_state);
			if(tmp_state==BINSTRUCT_STATE_ERASING){

				TOPIC_COMMANDS_ERROR("commands: upload/start rejected, erase in progress\n");
				result.rc = ERROR_CODE_COMMAND_ERASE_IN_PROGRESS;
				_req_done(&result);
				return;
			}

			TOPIC_COMMANDS_INFO("commands: upload/start - request accepted\n");

			struct_binary tmp_bin;

			defaults_struct_bin(&tmp_bin);

			/*
			 * update temporary struct in RAM with given parameters
			 */
			tmp_bin.size	= (uint32_t)round(json_data_incomming.get("size").get<double>());
			tmp_bin.crc		= (uint32_t)round(json_data_incomming.get("crc").get<double>());
			_bin_crc_received	= tmp_bin.crc;
			strncpy(tmp_bin.build_id, json_data_incomming.get("build_id").get<string>().c_str(), BINARY_BUILD_ID_MAX_LENGTH - 1);	// Minus 1, aby byla jistota, ze je strign null terminated.
			strncpy(tmp_bin.version,  json_data_incomming.get("version").get<string>().c_str(), BINARY_VERSION_MAX_LENGTH - 1);		// Minus 1, aby byla jistota, ze je strign null terminated.

			// update optional parameters if given
			if(json_data_incomming.contains("timestamp")){
				tmp_bin.timestamp = (uint32_t)round(json_data_incomming.get("timestamp").get<double>());
			}

			if(json_data_incomming.contains("usr_version")){
				strncpy(tmp_bin.usr_version, json_data_incomming.get("usr_version").get<string>().c_str(), BINARY_USR_VERSION_MAX_LENGTH - 1);	// Minus 1, aby byla jistota, ze je strign null terminated.
			}

			if(json_data_incomming.contains("usr_name")){
				strncpy(tmp_bin.usr_name, json_data_incomming.get("usr_name").get<string>().c_str(), BINARY_USR_NAME_MAX_LENGTH - 1);	// Minus 1, aby byla jistota, ze je strign null terminated.
			}

			BinManager::show_binary(&tmp_bin);

			/*
			 * BINARY UPDATE REQUEST IS VALID FROM NOW
			 */

			/*
			 * Check if buffer binary is different than current one
			 */
			rc = BinManager::buffer_check(&tmp_bin);
			if(rc==0){

				/*
				 * requested and current binary are the same (zero different bytes)
				 * is current binary valid?
				 * If yes, we are sure current binary is ready and it's true duplicity
				 */

				BinManager::get_state(BIN_COMPONENT_BUFFER, &tmp_state);
				if(tmp_state==BINSTRUCT_STATE_VALID){
					TOPIC_COMMANDS_WARNING("commands: upload/start: tried to upload duplicate binary, aborting\n");
					result.rc = ERROR_CODE_COMMAND_BIN_DUPLICITY;
					_req_done(&result);
					return;
				} else {
					TOPIC_COMMANDS_WARNING("commands: upload/start: binary is currently in buffer, but it's invalid\n");
				}
			} else {
				TOPIC_COMMANDS_WARNING("commands: upload/start: requested bin is different than bin in buffer, diff=%d\n", rc);
			}

			TOPIC_COMMANDS_WARNING("commands: upload/start: upload process continues\n");

			/*
			 * disable flashflag in all cases, from now there can be mess in extmem and integrity of files can be broken
			 */
			uint32_t tmp32;
			int rc = Configurator::get_flashflag(&tmp32);
			if(rc){
				TOPIC_COMMANDS_ERROR("commands: error getting flash flag from Configurator rc=%d\n",rc);
			}else if(tmp32){

				TOPIC_COMMANDS_INFO("commands: upload/start: disabling flashflag\n");
				rc = Configurator::set_flashflag(0);
				if(rc != 0){
					TOPIC_COMMANDS_ERROR("commands: upload/end: extmem write error.\n");
					result.rc = ERROR_CODE_EXTMEM_WRITE_ERROR;
					_req_done(&result);
					return;
				}
			} else {
				TOPIC_COMMANDS_INFO("commands: upload/start: flashflag wasn't enabled -> OK\n");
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
			_bin_size_written	 	= 0;

			// start timer
			_timer_upload.stop();
			_timer_upload.reset();
			_timer_upload.start();
			TOPIC_COMMANDS_ERROR("commands: upload/start: timer has started\n");

			/*
			 * send response
			 */
			TOPIC_COMMANDS_ERROR("commands: upload/start: command done\n");
			result.rc = ERROR_CODE_OK;
			_req_done(&result);
			return;


		/*****************************************************
		 *     UPLOAD -> END
		 *****************************************************/
		} else if (subtopic1.compare("end") == 0) {

			TOPIC_COMMANDS_INFO("commands: upload/end\n");

			/*
			 * CRC check before upload end
			 */
			if(_bin_crc_received==_bin_crc_calculated){
				TOPIC_COMMANDS_INFO("commands: crc OK (received=%d, calculated=%d)\n", _bin_crc_received, _bin_crc_calculated);
			} else {

				/*
				 * Stop timer
				 */
				_timer_upload.stop();
				TOPIC_COMMANDS_ERROR("commands: upload/start: timer has stopped\n");

				TOPIC_COMMANDS_ERROR("commands: crc ERROR (received=%d, calculated=%d)\n", _bin_crc_received, _bin_crc_calculated);
				result.rc = ERROR_CODE_COMMAND_CRC_ERROR;
				_req_done(&result);
				return;
			}

			// switching state will automatically save bin
			BinManager::set_state(BIN_COMPONENT_BUFFER, BINSTRUCT_STATE_VALID);
			BinManager::set_progress(BIN_COMPONENT_BUFFER, 0);
			BinManager::set_busy(BIN_COMPONENT_BUFFER, false);

			/*
			 * Stop timer
			 */
			_timer_upload.stop();
			TOPIC_COMMANDS_ERROR("commands: upload/start: timer has stopped\n");

			TOPIC_COMMANDS_INFO("commands: upload/end: sucessfuly ended\n");
			result.rc = ERROR_CODE_OK;
			_req_done(&result);
			return;

		/*****************************************************
		 *     UPLOAD -> DATA
		 *****************************************************/
		} else if (subtopic1.compare("data") == 0) {

			TOPIC_COMMANDS_TRACE("commands: upload/data\n");

			// compulsory labels "part", "size", "data", "crc"
			if(!json_data_incomming.contains("part") || !json_data_incomming.contains("size") || !json_data_incomming.contains("data") || !json_data_incomming.contains("crc")){

				_timer_upload.reset();
				TOPIC_COMMANDS_TRACE("commands: upload/data: timer reset\n");

				TOPIC_COMMANDS_ERROR("commands: missing label part or size or data or crc\n");
				result.rc = ERROR_CODE_MISSING_LABEL;
				_req_done(&result);
				return;
			}

			uint32_t part_index_received = 0;
			uint32_t part_size = 0;
			uint32_t part_crc_received = 0;
			uint32_t part_crc_calculated = 0;

			part_index_received	= (uint32_t)round(json_data_incomming.get("part").get<double>());
			part_size			= (uint32_t)round(json_data_incomming.get("size").get<double>());

			TOPIC_COMMANDS_TRACE("commands: upload/data: part_index = %d, part_size before base64 = %d bytes\n", part_index_received, json_data_incomming.get("data").get<string>().size());

			// TODO: #DEFINE VELIKOSTI
			unsigned char decoded_buffer[1024];
			size_t decoded_size;

			if(mbedtls_base64_decode(decoded_buffer, sizeof(decoded_buffer), &decoded_size, (unsigned char*)json_data_incomming.get("data").get<string>().c_str(), json_data_incomming.get("data").get<string>().size()) != 0){

				_timer_upload.reset();
				TOPIC_COMMANDS_TRACE("commands: upload/data: timer reset\n");

				TOPIC_COMMANDS_ERROR("commands: upload/data: base64 decode error\n");
				result.rc = ERROR_CODE_GENERAL_ERROR;
				_req_done(&result);
				return;
			}

			TOPIC_COMMANDS_DEBUG("commands: upload/data: base64 decode ok, decoded_size = %d ***\n", decoded_size);

			// at first CRC check must be done
			// othrewise part might be invalid and operations with part may be invalid too
			for(uint32_t i=0; i<decoded_size; i++){
				part_crc_calculated^=decoded_buffer[i];
			}

			part_crc_received = (uint32_t)round(json_data_incomming.get("crc").get<double>());
			TOPIC_COMMANDS_DEBUG("commands: upload/data: part CRC received = 0x%08X, calculated = 0x%08X\n", part_crc_received, part_crc_calculated);

			if(part_crc_received==part_crc_calculated){
				TOPIC_COMMANDS_DEBUG("commands: upload/data: part CRC OK\n");
			} else {

				_timer_upload.reset();
				TOPIC_COMMANDS_TRACE("commands: upload/data: timer reset\n");

				TOPIC_COMMANDS_ERROR("commands: upload/data: part CRC error\n");
				result.rc = ERROR_CODE_COMMAND_CRC_ERROR;
				_req_done(&result);
				return;
			}

			// check if part is expected
			if(part_index_received!=_part_index_expected){
				// vyhodí chybu o tom, že čeká něco jiného
				(*_json_outcomming)["part_required"] = picojson::value((double)_part_index_expected);

				_timer_upload.reset();
				TOPIC_COMMANDS_TRACE("commands: upload/data: timer reset\n");

				TOPIC_COMMANDS_ERROR("commands: upload/data: part #%d is unexpected, required part = %d\n", part_index_received, _part_index_expected);
				result.rc = ERROR_CODE_COMMAND_UNEXPECTED_PART;
				_req_done(&result);
				return;
			}

			/*
			 * FROM NOW PART IS CONSIDERED AS VALID
			 */

			_timer_upload.reset();
			TOPIC_COMMANDS_TRACE("commands: upload/data: timer reset\n");

			// will be removed in upload/end
			BinManager::set_state(BIN_COMPONENT_BUFFER, BINSTRUCT_STATE_INVALID);
			BinManager::set_busy(BIN_COMPONENT_BUFFER, true);

			// part is accepted now

			// whole binary CRC update
			// note: XOR is not associative (XOR cannot be undone)
			// so this must be done after part index is verified
			for(uint32_t i=0; i<decoded_size; i++){
				_bin_crc_calculated^=decoded_buffer[i];
			}

			TOPIC_COMMANDS_INFO("commands: upload/data: receiving part %d of binary, decoded part size %d\n", part_index_received, decoded_size);

			// zápis samotné binárky
			// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat, protože to se stalo v upload_start
			rc = _extmem->write_data(EXTPART_BUFFER, _bin_size_written, (unsigned char*)decoded_buffer, decoded_size, false);
			if(rc){

				TOPIC_COMMANDS_ERROR("commands: extmem write error=%d", rc);
				result.rc = ERROR_CODE_EXTMEM_WRITE_ERROR;
				_req_done(&result);
				return;
			}

			_bin_size_written += decoded_size;
			_part_index_expected++;

			/*
			 * update progress in BinManager
			 */
			uint32_t tmp32 = 0;
			uint32_t tmp_progress = 0;

			BinManager::get_size(BIN_COMPONENT_BUFFER, &tmp32);

			tmp_progress = (_bin_size_written*100)/tmp32;
			BinManager::set_progress(BIN_COMPONENT_BUFFER, (uint8_t)tmp_progress);

			TOPIC_COMMANDS_DEBUG("commands: upload/data: succesfully written %d bytes so far\n", _bin_size_written);
			result.rc = ERROR_CODE_OK;
			_req_done(&result);
			return;
		}

	/*****************************************************
	 *
	 *     TOPIC UPDATE
	 *
	 *****************************************************/
	} else if (subtopic0.compare("update") == 0) {
		/*****************************************************
		 *     UPDATE -> START
		 *****************************************************/
		if (subtopic1.compare("start") == 0) {
			bin_component_t 		component;

			// povinný label "component"
			if((!json_data_incomming.contains("component"))){

				TOPIC_COMMANDS_ERROR("commands: missing label 'component'\n");
				result.rc = ERROR_CODE_MISSING_LABEL;
				_req_done(&result);
				return;
			}

			if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "firmware") == 0){
				component = BIN_COMPONENT_FIRMWARE;
				TOPIC_COMMANDS_INFO("commands: update of component = firmware\n");
			} else if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "bootloader") == 0){
				component = BIN_COMPONENT_BOOTLOADER;
				TOPIC_COMMANDS_INFO("commands: update of component = bootloader\n");
			} else if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "backup") == 0){
				component = BIN_COMPONENT_BACKUP;
				TOPIC_COMMANDS_INFO("commands: update of component = backup\n");
			} else {

				TOPIC_COMMANDS_ERROR("commands: update of UNKNOWN COMPONENT");
				result.rc = ERROR_CODE_COMMAND_UNKNOWN_COMPONENT;
				_req_done(&result);
				return;
			}

			/*
			 * KONTROLA CRC
			 *
			 * Existují 2 způsoby, jak dostat do Yody binárku pro update
			 *
			 * - buď v tomto běhu programu byla binárka doručena, tudíž její CRC mám ve statické proměnné
			 *
			 * - nebo byla doručena do bufferu třeba před týdnem a mezi tím se zařízení několikrát restartovalo
			 *   tudíž crc v RAM nemám (ukládá se tam při komunikaci s Homerem)
			 *   V takovém případě přečtu očekávanou hodnotu z flashky a provedu kontrolu celé flashky.
			 *
			 */

			// pokud je přijatá hodnota nenulová,
			// znamená to, že se v tomto běhu programu posílala nějaká binárka
			// nemusím procházet celou flashku (trvá to), ale jenom porovnám hodnoty od Homera
			// todo: CRC klidně může být 0, co s tím?!
			if(_bin_crc_received){

				if(_bin_crc_received==_bin_crc_calculated){
					TOPIC_COMMANDS_INFO("commands: crc OK (received=%d, calculated=%d)\n", _bin_crc_received, _bin_crc_calculated);
				} else {

					TOPIC_COMMANDS_ERROR("commands: crc ERROR (received=%d, calculated=%d)\n", _bin_crc_received, _bin_crc_calculated);
					result.rc = ERROR_CODE_COMMAND_CRC_ERROR;
					_req_done(&result);
					return;
				}

			} else {

				TOPIC_COMMANDS_ERROR("commands: crc ERROR (received=%d, calculated=%d)\n", _bin_crc_received, _bin_crc_calculated);
				result.rc = ERROR_CODE_COMMAND_CRC_ERROR;
				_req_done(&result);
				return;
			}

			uint32_t	tmp_size;
			bin_state_t	tmp_state;

			BinManager::get_size(BIN_COMPONENT_BUFFER, &tmp_size);
			// binary has zero size -> missing
			if(tmp_size==0){
				TOPIC_COMMANDS_ERROR("commands: bin missing, update canceled\n");
				result.rc = ERROR_CODE_COMMAND_BIN_MISSING;
				_req_done(&result);
				return;
			}

			BinManager::get_state(BIN_COMPONENT_BUFFER, &tmp_state);
			// binary is not valid
			if(tmp_state!=BINSTRUCT_STATE_VALID){
				TOPIC_COMMANDS_ERROR("commands: bin invalid, update canceled\n");
				result.rc = ERROR_CODE_COMMAND_BIN_INVALID;
				_req_done(&result);
				return;
			}

			TOPIC_COMMANDS_ERROR("commands: bin in buffer seems to be OK, update continues\n");

			uint32_t rc = 0;

			switch(component){
			case BIN_COMPONENT_FIRMWARE:

				/*
				 * for IODA firmware update just enable flashflag and bootloader will do the rest
				 * to start update process Homer must restart this device
				 */
				TOPIC_COMMANDS_INFO("commands: update - IODA FW\n");

				rc = Configurator::set_flashflag(1);
				if(rc){
					TOPIC_COMMANDS_ERROR("commands: update - extmem write error\n");
					result.rc = ERROR_CODE_EXTMEM_WRITE_ERROR;
					_req_done(&result);
					return;
				}

				TOPIC_COMMANDS_INFO("commands: update - flashflag enabled\n");
				result.rc = ERROR_CODE_OK;
				_req_done(&result);
				return;

				break;

			case BIN_COMPONENT_BOOTLOADER:

				TOPIC_COMMANDS_INFO("commands: update: ioda bootloader update start\n");
				rc = BinManager::update_component(BIN_COMPONENT_BOOTLOADER);
				if(rc){

					TOPIC_COMMANDS_ERROR("commands: update: error while update ioda bootloader (err=%d)\n", rc);
					result.rc = ERROR_CODE_EXTMEM_WRITE_ERROR;
					_req_done(&result);
					return;
				}

				TOPIC_COMMANDS_INFO("commands: update: ioda bootloader updated succesfully\n");
				result.rc = ERROR_CODE_OK;
				_req_done(&result);
				return;

				break;

			case BIN_COMPONENT_BACKUP:

				uint32_t tmp32;
				rc = Configurator::get_autobackup(&tmp32);
				if(rc){
					TOPIC_COMMANDS_ERROR("commands: Configurator error\n");
					result.rc = ERROR_CODE_LOCK_ERROR;
					_req_done(&result);
					return;
				}
				if(tmp32){
					// if autobackup is enabled, static backup update is declined
					TOPIC_COMMANDS_ERROR("commands: update: backup update declined because autobackup feature is enabled\n", rc);
					result.rc = ERROR_CODE_COMMAND_AUTOBACKUP_ENABLED;
					_req_done(&result);
					return;
				}

				TOPIC_COMMANDS_INFO("commands: update: ioda BACKUP update start\n");
				rc = BinManager::update_component(BIN_COMPONENT_BACKUP);
				if(rc){

					TOPIC_COMMANDS_INFO("commands: update: error while update ioda BACKUP\n");
					result.rc = ERROR_CODE_EXTMEM_WRITE_ERROR;
					_req_done(&result);
					return;
				}

				TOPIC_COMMANDS_INFO("commands: update: ioda BACKUP updated succesfully\n");
				result.rc = ERROR_CODE_OK;
				_req_done(&result);
				return;

				break;

			}

		}

	/*****************************************************
	 *
	 *     TOPIC SYSTEM
	 *
	 *****************************************************/
	} else if (subtopic0.compare("system") == 0) {

		/*****************************************************
		 *     SYSTEM -> RESTART
		 *****************************************************/
		if (subtopic1.compare("restart") == 0) {

			TOPIC_COMMANDS_INFO("commands: system/restart\n");

			TOPIC_COMMANDS_ERROR("commands: restarting\n");
			result.rc = ERROR_CODE_OK;
			_req_done(&result);
			// NO RETURN

			// restart in 1 second
			ByzanceCore::restart(1);

			return;

		/*****************************************************
		 *     SYSTEM -> PING
		 *****************************************************/
		} else if (subtopic1.compare("ping") == 0) {

			TOPIC_COMMANDS_INFO("commands: system/ping\n");
			result.rc = ERROR_CODE_OK;
			_req_done(&result);
			return;

		/*****************************************************
		 *     SYSTEM -> BLINK
		 *****************************************************/
		} else if (subtopic1.compare("blink") == 0) {

			TOPIC_COMMANDS_INFO("commands: system/blink\n");

			// TODO: implement led blinking

			result.rc = ERROR_CODE_OK;
			_req_done(&result);
			return;

		} else {

			TOPIC_COMMANDS_ERROR("commands: unknown subtopic\n");
			result.rc = ERROR_CODE_UNKNOWN_TOPIC;
			_req_done(&result);
			return;
		}

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {

		TOPIC_COMMANDS_ERROR("commands: unknown subtopic\n");
		result.rc = ERROR_CODE_UNKNOWN_TOPIC;
		_req_done(&result);
		return;
	}

	TOPIC_COMMANDS_ERROR("commands: general error\n");
	result.rc = ERROR_CODE_GENERAL_ERROR;
	_req_done(&result);
	return;

}

/*
 * TODO: na tohle je uz vyrobena jina funce v support_functions, zahodit
 */
uint8_t MQTTCommands::parse_version(string * version, uint8_t * version_name, uint8_t * version_major, uint8_t * version_minor, uint8_t * version_patch){
	TOPIC_COMMANDS_TRACE("Input value: %s\n", version->c_str());

	// Najdu prvni tecku.
	int8_t first_dot = version->find(".");
	TOPIC_COMMANDS_TRACE("first_dot = %d\n", first_dot);

	// Najdu 2 tecku.
	int8_t second_dot = version->find(".", first_dot + 1);
	TOPIC_COMMANDS_TRACE("second_dot = %d\n", first_dot);

	// Nenasel jsem tecky, format verze je chybny (tato podminka ochrani pred runtime chybami)
	if((first_dot == -1) || (second_dot == -1)){
		TOPIC_COMMANDS_TRACE("Invalid version string.\n");
		return 1;
	}

	*version_name = version->c_str()[0];
	*version_major = atoi(version->substr(1, first_dot - 1).c_str());
	*version_minor = atoi(version->substr(first_dot + 1, second_dot - first_dot - 1).c_str());
	*version_patch = atoi(version->substr(second_dot + 1, version->length() - second_dot -1).c_str());

	TOPIC_COMMANDS_DEBUG("version_name:  %c\n", (char) *version_name);
	TOPIC_COMMANDS_DEBUG("version_major: %d\n", (int) *version_major);
	TOPIC_COMMANDS_DEBUG("version_minor: %d\n", (int) *version_minor);
	TOPIC_COMMANDS_DEBUG("version_patch: %d\n", (int) *version_patch);
	return 0;
}

void MQTTCommands::attach_done(void (*function)(worker_result*)) {
	TOPIC_COMMANDS_TRACE("commands: attaching done interrupt\n");
	_req_done = callback(function);
}

void MQTTCommands::yield(){

	// state erasing se zapne ve chvíli, kdy dám upload start
	// po ukončení "erasing" se přepne do "erased" a zapne se timer
	// na "erased" reaguje home a pošle první část binárky, načež se vnitřní stav změní na invalid a busy na true
	// timer se resetuje při kazdém přijatém partu binárky
	// pokud timer přeteče určitou hodnotu, vypne se busy status, čímž je korektně ukončen přerušený upload
	// pokud je přijata celá binárka, tak se taky taky upload ukončí

	if((_timer_upload.read_ms()>BIN_UPLOAD_TIMEOUT) && BinManager::is_busy(BIN_COMPONENT_BUFFER)){

		BinManager::set_state(BIN_COMPONENT_BUFFER, BINSTRUCT_STATE_INVALID);
		BinManager::set_busy(BIN_COMPONENT_BUFFER, false);
		BinManager::set_progress(BIN_COMPONENT_BUFFER, 0);

		TOPIC_COMMANDS_ERROR("commands: timeout for upload reached (t=%u), switching to idle\n", _timer_upload.read_ms());
		_timer_upload.stop();

	}

}
