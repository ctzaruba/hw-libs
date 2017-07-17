#if defined(TARGET_BYZANCE_YODAG2) || \
    defined(TARGET_BYZANCE_YODAG3E)

#include "YODA_Commands.h"

ExtMem*		YODACommands::_extmem;
IntMem*		YODACommands::_intmem;

uint32_t 	YODACommands::_bin_crc_calculated		= 0;
uint32_t 	YODACommands::_bin_crc_received 		= 0;
uint32_t 	YODACommands::_part_index_expected		= 0;
uint32_t 	YODACommands::_bin_size_written		= 0;

uint32_t	YODACommands::_erase_index;
uint32_t	YODACommands::_erase_counter;

string*		YODACommands::_slow_topic;
string*		YODACommands::_slow_msgid;

Callback<void(worker_result*)>	YODACommands::_req_done;
Callback<void(CommandsState_t)> YODACommands::_state_changed;

picojson::object*	YODACommands::_json_outcomming;
struct_config_yoda*	YODACommands::_config;
CommandsState_t 	YODACommands::_state;
struct_binary		YODACommands::_working_bin;
Timer 				YODACommands::_timer_upload;

void YODACommands::init(picojson::object* json_outcomming, struct_config_yoda* config, ExtMem *ext_mem, IntMem *int_mem){

	_json_outcomming = json_outcomming;

	_config = config;

	_extmem = ext_mem;
	_intmem = int_mem;

	_erase_index	= 0;
	_erase_counter	= 0;

	_state			= COMMANDS_STATE_NONE;
}

void YODACommands::init_slow(string* topic, string* msgid){
	_slow_topic = topic;
	_slow_msgid = msgid;
}

void YODACommands::process(picojson::value& json_data_incomming, string& subtopic_incomming){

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

			// erase is in progress and another erase request received
			if(ByzanceCore::state.buffer==STATE_BUFFER_ERASE){

				TOPIC_COMMANDS_ERROR("commands: upload/start rejected, erase in progress\n");
				result.rc = ERROR_CODE_COMMAND_ERASE_IN_PROGRESS;
				_req_done(&result);
				return;
			}

			TOPIC_COMMANDS_INFO("commands: upload/start\n");

			defaults_struct_bin(&_working_bin);

			/*
			 * update temporary struct in RAM with given parameters
			 */
			_working_bin.size	= (uint32_t)round(json_data_incomming.get("size").get<double>());
			_working_bin.crc	= (uint32_t)round(json_data_incomming.get("crc").get<double>());
			_bin_crc_received	= _working_bin.crc;
			strncpy(_working_bin.build_id, json_data_incomming.get("buildId").get<string>().c_str(), BINARY_BUILD_ID_MAX_LENGTH - 1);	// Minus 1, aby byla jistota, ze je strign null terminated.


			// Volitelne hodnoty zkusim vycist a ulozit.
			if(json_data_incomming.contains("version")){
				parse_version(&json_data_incomming.get("version").get<string>(), &(_working_bin.version_name), &(_working_bin.version_major), &(_working_bin.version_minor), &(_working_bin.version_patch));
			}
			if(json_data_incomming.contains("timestamp")){
				_working_bin.timestamp = (uint32_t)round(json_data_incomming.get("timestamp").get<double>());
			}
			if(json_data_incomming.contains("name")){
				strncpy(_working_bin.name, json_data_incomming.get("name").get<string>().c_str(), BINARY_NAME_MAX_LENGTH - 1);	// Minus 1, aby byla jistota, ze je strign null terminated.
			}

			show_binary(&_working_bin);

			/*
			 * BINARY UPDATE REQUEST IS VALID FROM NOW
			 */

			/*
			 *  load BUFFER struct to compare
			 */
			struct_binary tmp_bin;
			struct_clean(&tmp_bin, sizeof(tmp_bin));

			// load struct saved in BUFFER
			rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &tmp_bin, sizeof(struct_binary));
			if(rc){

				TOPIC_COMMANDS_ERROR("commands: upload/start: extmem read error.\n");
				result.rc = ERROR_CODE_EXTMEM_READ_ERROR;
				_req_done(&result);
				return;
			}

			// compare with requested struct
			// return how many bytes are different
			rc = struct_compare(&tmp_bin, &_working_bin, sizeof(struct_binary));
			if(rc){
				// current buffer is different than requested
				TOPIC_COMMANDS_INFO("commands: upload/start: requested buffer and saved binaries are different (diff=%d)\n", rc);

				// saved bin
				show_binary(&tmp_bin);

				// dont need tmp_bin anymore, can use it as dummy buffer

				// erase struct item in extmem
				// will be updated only if binary was sucesfully transferred
				defaults_struct_bin(&tmp_bin);
				rc = _extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &tmp_bin, sizeof(struct_binary));
				if(rc != 0){

					TOPIC_COMMANDS_ERROR("commands: upload/start: extmem write error.\n");
					result.rc = ERROR_CODE_EXTMEM_WRITE_ERROR;
					_req_done(&result);
					return;
				}

			} else {

				// requested and current binary are the same, return ERROR DUPLICITY
				TOPIC_COMMANDS_WARNING("commands: upload/start: tried to upload duplicate binary\n");
				result.rc = ERROR_CODE_COMMAND_BIN_DUPLICITY;
				_req_done(&result);
				return;
			}

			// TODO
			// TODO
			// TODO
			// check destination to prevent duplicate write
			// if there is an firmware update request, check current firmware if it's the same
			// analogically for backup and bootloader

			/*
			 * PREPARE ERASE EXTMEM PROCESS
			 */
			_part_index_expected	= 0;
			_bin_crc_calculated 	= 0;
			_bin_size_written	 	= 0;

			_erase_index	= _extmem->calculate_subsector_index(EXTPART_BUFFER);

			_erase_counter	= _extmem->calculate_subsector_index(EXTPART_BUFFER + _working_bin.size);
			_erase_counter -= _extmem->calculate_subsector_index(EXTPART_BUFFER);

			// TODO: ne nutně ++
			_erase_counter++;

			// store msgid and topic for later use in response
			_slow_msgid->assign(json_data_incomming.get("mid").get<string>());
			_slow_topic->assign(subtopic_incomming);

			/*
			 * set flags
			 */
			ByzanceCore::state.buffer = STATE_BUFFER_ERASE;

			// init erase as long-term process in background
			_state = COMMANDS_STATE_ERASE;
			_state_changed(_state);

			TOPIC_COMMANDS_INFO("commands: upload/start: erase extmem from index 0x%02X, num=0x%02X\n", _erase_index, _erase_counter);

			TOPIC_COMMANDS_ERROR("commands: upload/start: erase start\n");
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

			show_binary(&_working_bin);

			rc = _extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &_working_bin, sizeof(struct_binary));
			if(rc != 0){

				TOPIC_COMMANDS_ERROR("commands: upload/end: extmem write error.\n");
				result.rc = ERROR_CODE_EXTMEM_WRITE_ERROR;
				_req_done(&result);
				return;
			}

			ByzanceCore::state.buffer = STATE_BUFFER_IDLE;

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

			// set STATE_BUFFER_UPLOAD in every part
			// will be removed in upload/end
			ByzanceCore::state.buffer = STATE_BUFFER_UPLOAD;

			// part is accepted now

			// whole binary CRC update
			// note: XOR is not associative (XOR cannot be undone)
			// so this must be done after part index is verified
			for(uint32_t i=0; i<decoded_size; i++){
				_bin_crc_calculated^=decoded_buffer[i];
			}

			TOPIC_COMMANDS_INFO("commands: upload/data: receiving part %d of binary, decoded part size %d\n", part_index_received, decoded_size);

			// zápis samotné binárky yoda firmware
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
			Component_t 		component;
			char* 				updating_full_id;
			int16_t 			short_id;
			StateEnum_TypeDef 	state;
			// todo: refaktorovat na neco popisnejsiho
			// todo: zavest asi nejaky enum typu desek
			bool				yoda_update = 1;

			// povinný label "component" a "deviceId"
			if((!json_data_incomming.contains("component") || (!json_data_incomming.contains("deviceId")))){

				TOPIC_COMMANDS_ERROR("commands: missing label 'component' or 'deviceId'\n");
				result.rc = ERROR_CODE_MISSING_LABEL;
				_req_done(&result);
				return;
			}

			updating_full_id = (char*)json_data_incomming.get("deviceId").get<string>().c_str();

			//TOPIC_COMMANDS_TRACE("component full_id = %s\n", (char*)json_data_incomming.get("component").get<string>().c_str());
			//TOPIC_COMMANDS_INFO("updating_full_id  = %s\n", updating_full_id);
			//TOPIC_COMMANDS_INFO("Yoda full_id      = %s\n", ByzanceCore::_fullID);

			if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "firmware") == 0){
				component = COMPONENT_FIRMWARE;
				TOPIC_COMMANDS_INFO("commands: update of component = firmware, full_id = %s\n", updating_full_id);
			} else if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "bootloader") == 0){
				component = COMPONENT_BOOTLOADER;
				TOPIC_COMMANDS_INFO("commands: update of component = bootloader, full_id = %s\n",  updating_full_id);
			} else if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "backup") == 0){
				component = COMPONENT_BACKUP;
				TOPIC_COMMANDS_INFO("commands: update of component = backup, full_id = %s\n", updating_full_id);
			} else {

				TOPIC_COMMANDS_ERROR("commands: update of UNKNOWN COMPONENT");
				result.rc = ERROR_CODE_COMMAND_UNKNOWN_COMPONENT;
				_req_done(&result);
				return;
			}

			// todo: check size

			// zamknu si devlist, protože v dalším kroku s ním budu pracovat
			if(DevList::lock() != DEVLIST_OK){

				TOPIC_COMMANDS_ERROR("commands: devlist se nepodarilo zamknout, vracim error\n");
				result.rc = ERROR_CODE_GENERAL_ERROR;
				_req_done(&result);
				return;
			}

			// Kontrola predpokladu updatovaneho device (if to neni yoda, than kontrola)
			if(strncmp(updating_full_id, ByzanceCore::_fullID, FULL_ID_LENGTH) != 0){
				yoda_update = 0;

				// Zjistim si o jake jde zarizeni
				if(DevList::get_short_id(&short_id, updating_full_id) != DEVLIST_OK){

					DevList::unlock();

					TOPIC_COMMANDS_ERROR("commands: Yoda updatuje device - device not in DevList - %s\n", updating_full_id);
					result.rc = ERROR_CODE_COMMAND_UNKNOWN_FULLID;
					_req_done(&result);
					return;
				}
				TOPIC_COMMANDS_INFO("commands: Yoda updatuje device - short id = 0x%04X - %s\n", short_id, updating_full_id);


				// Podivat se na status - enumerated?
				if(DevList::get_state(&state, short_id) != DEVLIST_OK){

					DevList::unlock();

					TOPIC_COMMANDS_INFO("commands: chyba pri zjisteni device state - %d\n", state);
					result.rc = ERROR_CODE_COMMAND_INVALID_DEVICE_STATE;
					_req_done(&result);
					return;
				}
				if(!((state == DEV_STATE_ENUMERATED) || (state == DEV_STATE_TIMEOUT))){

					DevList::unlock();

					TOPIC_COMMANDS_INFO("commands: neplatny device state - %d\n", state);
					result.rc = ERROR_CODE_COMMAND_INVALID_DEVICE_STATE;
					_req_done(&result);
					return;
				}
			}

			DevList::unlock();

			// Prihodim 'update_state' do odpovedi
			if(yoda_update){
				(*_json_outcomming)["update_state"] = picojson::value((char*) "immediately");

				/*
				 * KONTROLA CRC
				 *
				 * Existují 2 způsoby, jak dostat do Yody binárku pro update
				 *
				 * - buď v tomto běhu programu byla binárka doručena, tudíž její CRC mám ve statické proměnné
				 *
				 * - nebo byla doručena do bufferu třeba před týdnem a mezi tím se Yoda několikrát restartoval
				 *   tudíž crc v RAM nemám (ukládá se tam při komunikaci s Homerem)
				 *   V takovém případě přečtu očekávanou hodnotu z flashky a provedu kontrolu celé flashky.
				 *
				 */

				// pokud je přijatá hodnota nenulová,
				// znamená to, že se v tomto běhu programu posílala nějaká binárka
				// nemusím procházet celou flashku (trvá to), ale jenom porovnám hodnoty od Homera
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
					// TODO: dodělat, ale Homer to zatím jinak stejně neumí
					//struct_binary bin_buffer;
					//pom = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &bin_buffer, sizeof(struct_binary));
				}


			} else {
				(*_json_outcomming)["update_state"] = picojson::value((char*) "longTerm");
			}

			uint32_t rc = 0;

			switch(component){
			case COMPONENT_FIRMWARE:
				if(yoda_update){

					/*
					 * for YODA firmware update just enable flashflag and bootloader will do the rest
					 * to start update process Homer must restart this device
					 */
					TOPIC_COMMANDS_INFO("commands: update - Yoda FW\n");
					// load structure with flashflag

					/*
					rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, _config, sizeof(struct_config_yoda));
					if(rc!=EXTMEM_OK){

						TOPIC_COMMANDS_ERROR("commands: update - extmem read error\n");
						result.rc = ERROR_CODE_EXTMEM_READ_ERROR;
						_req_done(&result);
						return;
					}
					*/

					// enable flashflag
					_config->flashflag = 1;
					// save structure with flashflag
					rc = _extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, _config, sizeof(struct_config_yoda));
					if(rc!=EXTMEM_OK){

						TOPIC_COMMANDS_ERROR("commands: update - extmem write error\n");
						result.rc = ERROR_CODE_EXTMEM_WRITE_ERROR;
						_req_done(&result);
						return;
					}

					TOPIC_COMMANDS_INFO("commands: update - flashflag enabled\n");
					result.rc = ERROR_CODE_OK;
					_req_done(&result);
					return;

				} else {

					TOPIC_COMMANDS_INFO("commands: update - Device FW\n");
					// load binary info and pass to sender
					struct_binary bin_buffer;
					rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &bin_buffer, sizeof(struct_binary));
					if(rc!=EXTMEM_OK){

						TOPIC_COMMANDS_ERROR("commands: update - extmem read error");
						result.rc = ERROR_CODE_EXTMEM_READ_ERROR;
						_req_done(&result);
						return;
					}

					// todo: show binary structure informations

					// pass binary to sender
					// todo: pass the whole binary structure instead of size
					ByzanceCore::_sender->send_bin(bin_buffer.size, short_id, BIN_TYPE_FW);

					TOPIC_COMMANDS_INFO("commands: update - binary passed to sender\n");
					result.rc = ERROR_CODE_OK;
					_req_done(&result);
					return;
				}

				break;

			case COMPONENT_BOOTLOADER:

				// update yoda bootloader
				if(yoda_update){

					TOPIC_COMMANDS_INFO("commands: update: yoda bootloader update start\n");
					rc = update_yoda_component(COMPONENT_BOOTLOADER, _extmem, _intmem);
					if(rc){

						TOPIC_COMMANDS_ERROR("commands: update: error while update yoda bootloader (err=%d)\n", rc);
						result.rc = ERROR_CODE_EXTMEM_WRITE_ERROR;
						_req_done(&result);
						return;
					}

					TOPIC_COMMANDS_INFO("commands: update: yoda bootloader updated succesfully\n");
					result.rc = ERROR_CODE_OK;
					_req_done(&result);
					return;

				// update device bootloader
				} else {

					TOPIC_COMMANDS_INFO("commands: update: device bootloader - start\n");

					// load buffer info
					struct_binary bin_buffer;
					rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &bin_buffer, sizeof(struct_binary));
					if(rc != EXTMEM_OK){

						TOPIC_COMMANDS_ERROR("commands: update - extmem read error=%d", rc);
						result.rc = ERROR_CODE_EXTMEM_READ_ERROR;
						_req_done(&result);
						return;
					}

					/*
					 * TODO: tady se Viktorovi předá celá struktura, ne jenom size
					 */
					ByzanceCore::_sender->send_bin(bin_buffer.size, short_id, BIN_TYPE_BOOT);

					TOPIC_COMMANDS_INFO("commands: update: device bootloader - pased to sender\n");
					result.rc = ERROR_CODE_OK;
					_req_done(&result);
					return;
				}
				break;

			case COMPONENT_BACKUP:

				// update yoda backup
				if(yoda_update){

					if(_config->autobackup){
						// if autobackup is enabled, static backup update is declined
						TOPIC_COMMANDS_ERROR("commands: update: backup update declined because autobackup feature is enabled\n", rc);
						result.rc = ERROR_CODE_COMMAND_AUTOBACKUP_ENABLED;
						_req_done(&result);
						return;
					}

					TOPIC_COMMANDS_INFO("commands: update: yoda BACKUP update start\n");
					rc = update_yoda_component(COMPONENT_BACKUP, _extmem, _intmem);
					if(rc){

						TOPIC_COMMANDS_INFO("commands: update: error while update yoda BACKUP\n");
						result.rc = ERROR_CODE_EXTMEM_WRITE_ERROR;
						_req_done(&result);
						return;
					}

					TOPIC_COMMANDS_INFO("commands: update: yoda BACKUP updated succesfully\n");
					result.rc = ERROR_CODE_OK;
					_req_done(&result);
					return;

				// update device backup
				} else {

					// device nema moznost nahrat zalozni binarku, vratim chybu
					TOPIC_COMMANDS_ERROR("commands: device backup update not supported\n");
					result.rc = ERROR_CODE_COMMAND_DEVICE_BACKUP_FAILED;
					_req_done(&result);
					return;
				}
				break;

			}

		/*****************************************************
		 *     UPDATE -> STATUS
		 *****************************************************/
		} else if (subtopic1.compare("status") == 0) {
			bool failed;
			int16_t short_id;
			uint32_t progress;


			// Zjisti, jak na tom prenos binarky je.
			progress = ByzanceCore::_sender->get_update_status(&short_id, &failed);
			(*_json_outcomming)["progress"] = picojson::value((double) progress);

			if(failed){

				// todo: add some console debug
				result.rc = ERROR_CODE_TX_BASE_LVL;
				_req_done(&result);
				return;

			}else{

				// todo: add some console debug
				result.rc = ERROR_CODE_OK;
				_req_done(&result);
				return;
			}
		} else {

			TOPIC_COMMANDS_ERROR("commands: unknown subtopic\n");
			result.rc = ERROR_CODE_UNKNOWN_TOPIC;
			_req_done(&result);
			return;
		}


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
			TOPIC_COMMANDS_TRACE("commands: yoda is requesting device/remove\n");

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

#ifdef RESET
			/*****************************************************
			 *     ODESLÁNÍ ODPOVĚDI
			 *     jediná výjimka, kde se odpověď pošle
			 *     už při commandech
			 *****************************************************/
			message_struct msg_out;

			/*
			 * možná předělat serializaci
			 */

			// serializace odpovědi
			//(*_json_outcomming)["status"] = picojson::value("ok");
			string str = picojson::value(*_json_outcomming).serialize();
			TOPIC_COMMANDS_TRACE("commands: restart response len = %d\n", str.length());

			if(!str.empty()){
				message_struct msg_out;
				msg_out.payload = str.c_str();
				msg_out.topic+="command_out/";
				msg_out.topic+=subtopic1;
				TOPIC_COMMANDS_TRACE("commands: topic = %s, payload = %s\n", msg_out.topic.c_str(), msg_out.payload.c_str());

				ByzanceClient::send_message(DEVTYPE_YODA, &msg_out);
			}
#endif

			TOPIC_COMMANDS_ERROR("commands: restarting\n");
			result.rc = ERROR_CODE_OK;
			_req_done(&result);
			// NO RETURN

			/*
			// wait to send response to homer
			Thread::wait(1000);

			HAL_NVIC_SystemReset();
			*/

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
uint8_t YODACommands::parse_version(string * version, uint8_t * version_name, uint8_t * version_major, uint8_t * version_minor, uint8_t * version_patch){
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

void YODACommands::attach_state_changed(void (*function)(CommandsState_t)) {
	TOPIC_COMMANDS_TRACE("commands: attaching state changed interrupt\n");
	_state_changed = callback(function);
}

void YODACommands::attach_done(void (*function)(worker_result*)) {
	TOPIC_COMMANDS_TRACE("commands: attaching done interrupt\n");
	_req_done = callback(function);
}

void YODACommands::yield(){

	if(_state==COMMANDS_STATE_ERASE){

		if(_erase_index<_erase_counter){
			// todo: pak to bude debug
			TOPIC_COMMANDS_INFO("commands: procedure: erasing subsector no. 0x%08X\n", _erase_index);
			_extmem->erase_subsectors(_erase_index, 1);
			_erase_index++;

			ByzanceCore::state.buffer_perc = (100*_erase_index)/_erase_counter;

		} else {

			/*
			 * result struct
			 */
			worker_result result;
			string topic_out;
			topic_out.assign("command_out/");
			topic_out.append(*_slow_topic);
			result.topic = &topic_out;

			_json_outcomming->clear();
			result.json_out	= _json_outcomming;

			 // vložím od ochozího jsonu stejný mid, jako je příchozí mid
			(*_json_outcomming)["mid"] = picojson::value(_slow_msgid->c_str());

			TOPIC_COMMANDS_WARNING("commands: procedure: erased = %d bytes\n", _erase_counter*_extmem->get_subsector_size());
			result.rc = ERROR_CODE_OK;
			_req_done(&result);

			_timer_upload.start();

			_state = COMMANDS_STATE_UPLOAD;
			_state_changed(_state);

		}

	}

	// need attention + task erase se zapne ve chvíli, kdy dám upload start
	// po ukončení task erase se se yoda přepne na task upload a zapne se timer

	// timer se resetuje při kazdém přijatém partu binárky v task upload
	// pokud timer přeteče určitou hodnotu, vypne se task upload ukončí
	// pokud je přijata celá binárka, tak se taky taky upload ukončí

	if((_timer_upload.read_ms()>BIN_UPLOAD_TIMEOUT) && (_state != COMMANDS_STATE_NONE)){
		//_need_attention.call(false);

		_state = COMMANDS_STATE_NONE;
		_state_changed(_state);

	}

}

#endif /* TARGETS DEFINED */
