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

			// compulsory labels "size", "crc" and "buildId"
			if(!json_data_incomming.contains("size") || !json_data_incomming.contains("crc") || !json_data_incomming.contains("buildId")){

				TOPIC_COMMANDS_ERROR("commands: start: missing label 'size' or 'crc' or 'buildId'\n");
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

			TOPIC_COMMANDS_INFO("commands: upload/start\n");

			struct_binary tmp_bin;

			defaults_struct_bin(&tmp_bin);

			/*
			 * update temporary struct in RAM with given parameters
			 */
			tmp_bin.size	= (uint32_t)round(json_data_incomming.get("size").get<double>());
			tmp_bin.crc		= (uint32_t)round(json_data_incomming.get("crc").get<double>());
			_bin_crc_received	= tmp_bin.crc;
			strncpy(tmp_bin.build_id, json_data_incomming.get("buildId").get<string>().c_str(), BINARY_BUILD_ID_MAX_LENGTH - 1);	// Minus 1, aby byla jistota, ze je strign null terminated.


			// Volitelne hodnoty zkusim vycist a ulozit.
			if(json_data_incomming.contains("version")){
				parse_version(&json_data_incomming.get("version").get<string>(), &(tmp_bin.version_name), &(tmp_bin.version_major), &(tmp_bin.version_minor), &(tmp_bin.version_patch));
			}
			if(json_data_incomming.contains("timestamp")){
				tmp_bin.timestamp = (uint32_t)round(json_data_incomming.get("timestamp").get<double>());
			}
			if(json_data_incomming.contains("name")){
				strncpy(tmp_bin.name, json_data_incomming.get("name").get<string>().c_str(), BINARY_NAME_MAX_LENGTH - 1);	// Minus 1, aby byla jistota, ze je strign null terminated.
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
					TOPIC_COMMANDS_WARNING("commands: upload/start: tried to upload duplicate binary\n");
					result.rc = ERROR_CODE_COMMAND_BIN_DUPLICITY;
					_req_done(&result);
					return;
				}
			}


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
			_timer_upload.start();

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

				TOPIC_COMMANDS_ERROR("commands: upload/data: part CRC error\n");
				result.rc = ERROR_CODE_COMMAND_CRC_ERROR;
				_req_done(&result);
				return;
			}

			// check if part is expected
			if(part_index_received!=_part_index_expected){
				// vyhodí chybu o tom, že čeká něco jiného
				(*_json_outcomming)["part_required"] = picojson::value((double)_part_index_expected);

				TOPIC_COMMANDS_ERROR("commands: upload/data: part #%d is unexpected, required part = %d\n", part_index_received, _part_index_expected);
				result.rc = ERROR_CODE_COMMAND_UNEXPECTED_PART;
				_req_done(&result);
				return;
			}

			/*
			 * FROM NOW PART IS CONSIDERED AS VALID
			 */

			_timer_upload.reset();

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

#ifdef NECHCI
			// load pending bin info
			struct_binary tmp_bin;
			struct_clean(&tmp_bin, sizeof(tmp_bin));

			rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &tmp_bin, sizeof(struct_binary));
			if(rc){
				TOPIC_COMMANDS_ERROR("commands: binary to update read error\n");
				result.rc = ERROR_CODE_EXTMEM_READ_ERROR;
				_req_done(&result);
				return;
			}
#endif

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

#if BYZANCE_SUPPORTS_PROTOCOL
	/*****************************************************
	 *
	 *     TOPIC DEVICE
	 *
	 *****************************************************/
	} else if (subtopic0.compare("device") == 0) {

		// ve všech třech následujících funkcích je povinný label "deviceId".
		if(!(json_data_incomming.contains("deviceId") || json_data_incomming.contains("device_count"))){

			TOPIC_COMMANDS_ERROR("commands: missing label deviceId or device_count\n");
			result.rc = ERROR_CODE_MISSING_LABEL;
			_req_done(&result);
			return;
		}

		/*****************************************************
		 *     DEVICE -> ADD
		 *****************************************************/
		if (subtopic1.compare("add") == 0) {
			TOPIC_COMMANDS_INFO("commands: device/add\n");

			TOPIC_COMMANDS_TRACE("commands: device/add: devlist lock\n");
			if(DevList::lock() != DEVLIST_OK){

				TOPIC_COMMANDS_ERROR("commands: device/add devlist se nepodarilo zamknout, vracim error\n");
				result.rc = ERROR_CODE_GENERAL_ERROR;
				_req_done(&result);
				return;
			}

			char * full_id = (char*) json_data_incomming.get("deviceId").get<string>().c_str();

			// Pridam device a rovnou zkontroluju vysledek operace.
			if(DevList::add_device(NULL, full_id, 1) != DEVLIST_OK){

				DevList::unlock();

				TOPIC_COMMANDS_ERROR("commands: device/add: add failed\n");
				result.rc = ERROR_CODE_COMMAND_ADD_FAILED;
				_req_done(&result);
				return;
			}
			// Poresim jeste state zarizeni - muze byt enumerovano (atd), Homer ho smazanim natvrdo zakaze
			if((DevList::set_state(full_id, DEV_STATE_ADD) != DEVLIST_OK)){

				DevList::print();
				DevList::unlock();

				TOPIC_COMMANDS_ERROR("commands: device/add: set state failed (DevList err)\n");
				result.rc = ERROR_CODE_COMMAND_REMOVE_FAILED;
				_req_done(&result);
				return;
			}

			if((DevList::set_activity_cntr(full_id, 0) != DEVLIST_OK)){

				DevList::print();
				DevList::unlock();

				TOPIC_COMMANDS_ERROR("commands: device/add: set activity cntr failed (DevList err)\n");
				result.rc = ERROR_CODE_COMMAND_REMOVE_FAILED;
				_req_done(&result);
				return;
			}

			DevList::unlock();

			TOPIC_COMMANDS_TRACE("commands: device/add: successfully done\n");
			result.rc = ERROR_CODE_OK;
			_req_done(&result);
			return;


		/*****************************************************
		 *     DEVICE -> REMOVE
		 *****************************************************/
		} else if (subtopic1.compare("remove") == 0) {
			TOPIC_COMMANDS_TRACE("commands: ioda is requesting device/remove\n");

			TOPIC_COMMANDS_TRACE("commands: device/remove: devlist lock\n");
			if(DevList::lock() != DEVLIST_OK){

				TOPIC_COMMANDS_ERROR("commands: device/remove: devlist se nepodarilo zamknout, vracim error\n");
				result.rc = ERROR_CODE_GENERAL_ERROR;
				_req_done(&result);
				return;
			}

			char * full_id = (char*) json_data_incomming.get("deviceId").get<string>().c_str();
			TOPIC_COMMANDS_INFO("commands: remove: fullid=%s\n", full_id);
			if(DevList::remove_device(full_id, false, true) != DEVLIST_OK){

				DevList::print();
				DevList::unlock();

				TOPIC_COMMANDS_ERROR("commands: device/remove: failed (DevList err)\n");
				result.rc = ERROR_CODE_COMMAND_REMOVE_FAILED;
				_req_done(&result);
				return;
			}

			StateEnum_TypeDef state;
			if((DevList::get_state(&state, full_id) != DEVLIST_OK)){

				DevList::print();
				DevList::unlock();

				TOPIC_COMMANDS_ERROR("commands: device/remove: get state failed (DevList err)\n");
				result.rc = ERROR_CODE_COMMAND_REMOVE_FAILED;
				_req_done(&result);
				return;
			}

			// Mrtva zarizeni se ani nebudu pokouset deenumerovat, rovnou je smazu z pameti.
			//if((state == DEV_STATE_DEAD)  || (state == DEV_STATE_TIMEOUT) || (state == DEV_STATE_ALIVE) || (state == DEV_STATE_UNKNOWN) || (state == DEV_STATE_ADD) || (state == DEV_STATE_REMOVE)){
			if((state != DEV_STATE_ENUMERATED) && (state != DEV_STATE_DISCONNECTED)){
				TOPIC_COMMANDS_INFO("commands: device/remove: dead device - state = %d\n", state);
				if(DevList::set_state(full_id, DEV_STATE_DISCONNECTED) != DEVLIST_OK){

					DevList::print();
					DevList::unlock();

					TOPIC_COMMANDS_ERROR("commands: device/remove: set_state DEV_STATE_DISCONNECTED failed\n");
					result.rc = ERROR_CODE_COMMAND_REMOVE_FAILED;
					_req_done(&result);
					return;
				}

				DevList::unlock();

				TOPIC_COMMANDS_TRACE("commands: device/remove: successfully removed\n");
				result.rc = ERROR_CODE_OK;
				_req_done(&result);
				return;
			}


			// Poresim jeste state zarizeni - muze byt enumerovano (atd), Homer ho smazanim natvrdo zakaze
			if((DevList::set_state(full_id, DEV_STATE_REMOVE) != DEVLIST_OK)){

				DevList::print();
				DevList::unlock();

				TOPIC_COMMANDS_ERROR("commands: device/remove: set state failed (DevList err)\n");
				result.rc = ERROR_CODE_COMMAND_REMOVE_FAILED;
				_req_done(&result);
				return;
			}
			if((DevList::set_activity_cntr(full_id, 0) != DEVLIST_OK)){

				DevList::print();
				DevList::unlock();

				TOPIC_COMMANDS_ERROR("commands: device/remove: set activity cntr failed (DevList err)\n");
				result.rc = ERROR_CODE_COMMAND_REMOVE_FAILED;
				_req_done(&result);
				return;
			}

			DevList::unlock();

			TOPIC_COMMANDS_TRACE("commands: device/remove: successfully removed\n");
			result.rc = ERROR_CODE_OK;
			_req_done(&result);
			return;

		/*****************************************************
		 *     DEVICE -> GET
		 *****************************************************/
		} else if (subtopic1.compare("get") == 0) {

			TOPIC_COMMANDS_TRACE("commands: device/get\n");

			TOPIC_COMMANDS_TRACE("commands: device/get: devlist lock\n");
			if(DevList::lock() != DEVLIST_OK){

				TOPIC_COMMANDS_ERROR("commands: device/get: devlist lock unsuccessful, return error\n");
				result.rc = ERROR_CODE_GENERAL_ERROR;
				_req_done(&result);
				return;
			}

			// argument má 24 bytů == očekávám pravděpodobně full id
			if((json_data_incomming.contains("deviceId") == true) && (strlen((char*)json_data_incomming.get("deviceId").get<string>().c_str()) == 24)){

				TOPIC_COMMANDS_INFO("commands: device/get: full id = %s\n", (char*)json_data_incomming.get("deviceId").get<string>().c_str());

				int16_t short_id = 0;

				// chyba pri zjistovani
				if(DevList::get_short_id(&short_id, (char*)json_data_incomming.get("deviceId").get<string>().c_str()) != DEVLIST_OK){

					DevList::unlock();

					TOPIC_COMMANDS_ERROR("commands: device/get: unknown full id (DevList err)\n");
					result.rc = ERROR_CODE_COMMAND_UNKNOWN_FULLID;
					_req_done(&result);
					return;

				} else {

					(*_json_outcomming)["full_id"] = picojson::value((char*)json_data_incomming.get("deviceId").get<string>().c_str());
					(*_json_outcomming)["short_id"] = picojson::value((double)short_id);

					TOPIC_COMMANDS_TRACE("commands: device/get: print listu\n");
					DevList::print();
					TOPIC_COMMANDS_TRACE("commands: device/get: print listu\n");

					/*
					 * TODO: dodělat
					 */
					bool saved;
					if(DevList::is_saved(&saved, short_id) != DEVLIST_OK){
						TOPIC_COMMANDS_ERROR("commands: device/get: is_saved se pokazilo!!!!\n");
					}

					TOPIC_COMMANDS_ERROR("saved = %d\n", (int)saved);
					(*_json_outcomming)["saved"] = picojson::value(saved);


					ItfEnum_TypeDef itf;
					if(DevList::get_itf(&itf, short_id) != DEVLIST_OK){
						TOPIC_COMMANDS_ERROR("commands: device/get: get_itf se pokazilo!!!!\n");
					}
					(*_json_outcomming)["interface"] = picojson::value((double) itf);

					StateEnum_TypeDef state;
					if(DevList::get_state(&state, short_id) != DEVLIST_OK){
						TOPIC_COMMANDS_ERROR("commands: device/get: get_state se pokazilo!!!!\n");
					}
					(*_json_outcomming)["state"] = picojson::value((double) state);

					DevList::unlock();

					TOPIC_COMMANDS_TRACE("commands: device/get: devlist got successfully\n");
					result.rc = ERROR_CODE_OK;
					_req_done(&result);
					return;
				}

			// Argument je typu index v textove podobe
			} else if((json_data_incomming.contains("device_count") == true)){

				TOPIC_COMMANDS_INFO("commands: device/get: cnt = %s\n", (char*)json_data_incomming.get("device_count").get<string>().c_str());

				char* full_id;
				int16_t short_id;

				// Vyctu si full id device podle predaneho indexu.
				if(DevList::get_full_id_at_index(&full_id, atoi((char*)json_data_incomming.get("device_count").get<string>().c_str())) != DEVLIST_OK){

					DevList::unlock();

					TOPIC_COMMANDS_ERROR("commands: device/get: unknown index %s (DevList err)\n",  atoi((char*)json_data_incomming.get("device_count").get<string>().c_str()));
					result.rc = ERROR_CODE_COMMAND_UNKNOWN_SHORTID;
					_req_done(&result);
					return;

				// device OK
				} else {
					if(DevList::get_short_id(&short_id, full_id) != DEVLIST_OK){

						DevList::unlock();

						TOPIC_COMMANDS_ERROR("commands: device/get: get short id err\n");
						result.rc = ERROR_CODE_COMMAND_UNKNOWN_SHORTID;
						_req_done(&result);
						return;
					}

					(*_json_outcomming)["full_id"] = picojson::value(full_id);
					(*_json_outcomming)["short_id"] = picojson::value((double)short_id);

					bool saved;
					DevList::is_saved(&saved, short_id);
					(*_json_outcomming)["saved"] = picojson::value(saved);

					ItfEnum_TypeDef itf;
					DevList::get_itf(&itf, short_id);
					(*_json_outcomming)["interface"] = picojson::value((double) itf);

					StateEnum_TypeDef state;
					DevList::get_state(&state, short_id);
					(*_json_outcomming)["state"] = picojson::value((double) state);

					DevList::unlock();

					TOPIC_COMMANDS_TRACE("commands: device/get: device got successfully\n");
					result.rc = ERROR_CODE_OK;
					_req_done(&result);
					return;
				}

			// Jiny argument -> chyba.
			} else {

				DevList::unlock();

				TOPIC_COMMANDS_ERROR("commands: device/get: only JSON labels deviceId or device_count supported\n");
				result.rc = ERROR_CODE_COMMAND_UNKNOWN_FULLID;
				_req_done(&result);
				return;
			}
		} else {

			TOPIC_COMMANDS_ERROR("commands: device/get: unknown subtopic\n");
			result.rc = ERROR_CODE_UNKNOWN_TOPIC;
			_req_done(&result);
			return;
		}
#endif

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

/*
void MQTTCommands::attach_state_changed(void (*function)(CommandsState_t)) {
	TOPIC_COMMANDS_TRACE("commands: attaching state changed interrupt\n");
	_state_changed = callback(function);
}
*/

void MQTTCommands::attach_done(void (*function)(worker_result*)) {
	TOPIC_COMMANDS_TRACE("commands: attaching done interrupt\n");
	_req_done = callback(function);
}

void MQTTCommands::yield(){

	// need attention + task erase se zapne ve chvíli, kdy dám upload start
	// po ukončení task erase se se ioda přepne na task upload a zapne se timer

	// timer se resetuje při kazdém přijatém partu binárky v task upload
	// pokud timer přeteče určitou hodnotu, vypne se task upload ukončí
	// pokud je přijata celá binárka, tak se taky taky upload ukončí

	if((_timer_upload.read_ms()>BIN_UPLOAD_TIMEOUT) && BinManager::is_busy(BIN_COMPONENT_BUFFER)){
		//_need_attention.call(false);

		//_state = COMMANDS_STATE_NONE;
		//_state_changed(_state);

		BinManager::set_state(BIN_COMPONENT_BUFFER, BINSTRUCT_STATE_INVALID);
		BinManager::set_busy(BIN_COMPONENT_BUFFER, false);
		BinManager::set_progress(BIN_COMPONENT_BUFFER, 0);

		TOPIC_COMMANDS_ERROR("commands: timeout for upload reached, switching to idle\n");

		// TODO: implement
		// ByzanceCore::state.buffer_busy	= false;

	}

}
