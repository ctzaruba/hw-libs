#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2Commands.h"

ExtMem *YodaG2Commands::_extmem;
IntMem *YodaG2Commands::_intmem;


void YodaG2Commands::init(ExtMem *ext_mem, IntMem *int_mem){
	_extmem = ext_mem;
	_intmem = int_mem;
}

uint32_t YodaG2Commands::process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming){

	TOPIC_COMMANDS_TRACE("commands: callback\n");

	/*
	 * Následujících 5 skupin proměnných by mohly být spojené do jedné skupiny
	 *
	 * Tento přístup ale přináší možnost toho, že packety s firmwarem
	 * můžou chodit různě namíchané pro různé zařízení a aplikace proti tomu bude odolná
	 * a packety správně interpretuje
	 */

	static uint32_t binary_crc_calculated;
	static uint32_t binary_size_written;

	static binary_struct tmp_bin;

	string subtopic0;
	string subtopic1;
	char pom;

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
				return ERROR_CODE_MISSING_LABEL;
			}

			uint32_t subsector_begin = 0;
			uint32_t subsector_counter = 0;

			TOPIC_COMMANDS_INFO("commands: upload/start\n");

			/*
			 * erase current buffer struct in extmem
			 */
			tmp_bin.version_name	= 'V';
			tmp_bin.version_major	= 0;
			tmp_bin.version_minor	= 0;
			tmp_bin.version_patch	= 0;
			tmp_bin.size			= 0;
			tmp_bin.crc				= 0;
			tmp_bin.timestamp		= 0;
			strcpy(tmp_bin.build_id, "UNKNOWN\n");
			strcpy(tmp_bin.name, "UNKNOWN\n");
			pom = _extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &tmp_bin, sizeof(binary_struct));

			/*
			 * update temporary struct in RAM with given parameters
			 */
			tmp_bin.size	= (uint32_t)round(json_data_incomming.get("size").get<double>());
			tmp_bin.crc		= (uint32_t)round(json_data_incomming.get("crc").get<double>());
			strcpy(tmp_bin.build_id, json_data_incomming.get("buildId").get<string>().c_str());
			// todo: update other values

			TOPIC_COMMANDS_DEBUG("commands: upload/start: *** given_binary ***\n");
			TOPIC_COMMANDS_DEBUG("commands: upload/start: version:	\t %c%d.%d.%d\n", tmp_bin.version_name, tmp_bin.version_major, tmp_bin.version_minor, tmp_bin.version_patch);
			TOPIC_COMMANDS_DEBUG("commands: upload/start: size:		\t %d bytes", tmp_bin.size);
			TOPIC_COMMANDS_DEBUG("commands: upload/start: crc:		\t 0x%08X\n", tmp_bin.crc);
			TOPIC_COMMANDS_DEBUG("commands: upload/start: timestamp:\t %d", tmp_bin.timestamp);
			TOPIC_COMMANDS_DEBUG("commands: upload/start: build_id:	\t %s", tmp_bin.build_id);
			TOPIC_COMMANDS_DEBUG("commands: upload/start: name:		\t %s", tmp_bin.name);

			binary_crc_calculated = 0;
			binary_size_written = 0;	 // Jo srat na init promenycch se nevyplaci..

			/*
			 * ERASE EXTMEM
			 */
			subsector_begin		= _extmem->calculate_subsector_index(EXTPART_BUFFER);
			subsector_counter	= _extmem->calculate_subsector_index(EXTPART_BUFFER + tmp_bin.size) - _extmem->calculate_subsector_index(EXTPART_BUFFER) + 1;
			TOPIC_COMMANDS_DEBUG("commands: upload/start: erasing %d subsectors from subsector no. 0x%08X\n", subsector_counter, subsector_begin);

			uint32_t i = 0;
			for(i=subsector_begin; i<subsector_counter; i++){
				TOPIC_COMMANDS_DEBUG("commands: upload/start: erasing subsector %d from %d\n", i, subsector_counter);
				_extmem->erase_subsectors(i, 1);
				// mazani trva dost dlouho a mezi tim musi bezet i jine procesy a volat se watchdog
				Byzance::_wd->service();
			}

			TOPIC_COMMANDS_DEBUG("commands: upload/start: erased = %d bytes\n", subsector_counter*_extmem->get_subsector_size());



			return ERROR_CODE_OK;

		/*****************************************************
		 *     UPLOAD -> END
		 *****************************************************/
		} else if (subtopic1.compare("end") == 0) {

			TOPIC_COMMANDS_INFO("commands: upload/end\n");

			TOPIC_COMMANDS_DEBUG("commands: binary CRC expected = %u, calculated = %u\n", tmp_bin.crc, binary_crc_calculated);

			// todo: tady se overi jedno s druhym CRC

			pom = _extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &tmp_bin, sizeof(binary_struct));
			if(pom != 0){
				TOPIC_COMMANDS_ERROR("commands: upload/end: extmem write error.\n");
				return ERROR_CODE_EXTMEM_WRITE_ERROR;
			}

			return ERROR_CODE_OK;

		/*****************************************************
		 *     UPLOAD -> DATA
		 *****************************************************/
		} else if (subtopic1.compare("data") == 0) {

			TOPIC_COMMANDS_TRACE("commands: upload/data\n");

			// compulsory labels "part", "size", "data", "crc"
			if(!json_data_incomming.contains("part") || !json_data_incomming.contains("size") || !json_data_incomming.contains("data") || !json_data_incomming.contains("crc")){
				TOPIC_COMMANDS_ERROR("commands: missing label part or size or data or crc\n");
				return ERROR_CODE_MISSING_LABEL;
			}

			uint32_t part_index = 0;
			uint32_t part_size = 0;
			uint32_t part_crc_received = 0;
			uint32_t part_crc_calculated = 0;

			part_index	= (uint32_t)round(json_data_incomming.get("part").get<double>());
			part_size	= (uint32_t)round(json_data_incomming.get("size").get<double>());

			TOPIC_COMMANDS_TRACE("commands: upload/data: part_index = %d, part_size = %d\n", part_index, part_size);

			unsigned char decoded_buffer[1024];
			size_t decoded_size;

			if(mbedtls_base64_decode(decoded_buffer, sizeof(decoded_buffer), &decoded_size, (unsigned char*)json_data_incomming.get("data").get<string>().c_str(), part_size) == 0){
				TOPIC_COMMANDS_DEBUG("commands: upload/data: base64 decode ok, decoded_size = %d ***\n", decoded_size);

				// prepocita CRC konkretniho packetu
				for(uint32_t i=0; i<decoded_size; i++){
					part_crc_calculated+=decoded_buffer[i];
				}

				part_crc_received = (uint32_t)round(json_data_incomming.get("crc").get<double>());
				TOPIC_COMMANDS_DEBUG("commands: upload/data: part CRC received = 0x%08X, calculated = 0x%08X\n", part_crc_received, part_crc_calculated);

				if(part_crc_received==part_crc_calculated){
					TOPIC_COMMANDS_DEBUG("commands: upload/data: part CRC OK\n");
				} else {
					TOPIC_COMMANDS_ERROR("commands: upload/data: part CRC error\n");
					return ERROR_CODE_COMMAND_CRC_ERROR;
				}
			} else {
				TOPIC_COMMANDS_ERROR("commands: upload/data: base64 decode error\n");
				return ERROR_CODE_GENERAL_ERROR;
			}
			TOPIC_COMMANDS_INFO("commands: upload/data: receiving part %d of binary, decoded part size %d\n", part_index, decoded_size);


			// zápis samotné binárky yoda firmware
			// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat, protože to se stalo v upload_start
			_extmem->write_data(EXTPART_BUFFER, binary_size_written, (unsigned char*)decoded_buffer, decoded_size, false);
			binary_size_written += decoded_size;
			binary_crc_calculated += part_crc_calculated;

			TOPIC_COMMANDS_DEBUG("commands: upload/data: succesfully written %d bytes so far\n", binary_size_written);
			return ERROR_CODE_OK;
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
			Component_TypeDef 	component;
			char* 				updating_full_id;
			int16_t 			short_id;
			StateEnum_TypeDef 	state;
			// todo: refaktorovat na neco popisnejsiho
			// todo: zavest asi nejaky enum typu desek
			bool				yoda_update = 1;

			// povinný label "component" a "deviceId"
			if((!json_data_incomming.contains("component") || (!json_data_incomming.contains("deviceId")))){
				TOPIC_COMMANDS_ERROR("commands: missing label 'component' or 'deviceId'\n");
				return ERROR_CODE_MISSING_LABEL;
			}

			updating_full_id = (char*)json_data_incomming.get("deviceId").get<string>().c_str();

			TOPIC_COMMANDS_TRACE("component full_id = %s\n", (char*)json_data_incomming.get("component").get<string>().c_str());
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
				return ERROR_CODE_COMMAND_UNKNOWN_COMPONENT;
			}

			// zamknu si devlist, protože v dalším kroku s ním budu pracovat
			if(DevList::lock() != DEVLIST_OK){
				TOPIC_COMMANDS_ERROR("commands: devlist se nepodarilo zamknout, vracim error\n");
				return ERROR_CODE_GENERAL_ERROR;
			}

			// Kontrola predpokladu updatovaneho device (if to neni yoda, than kontrola)
			if(strncmp(updating_full_id, ByzanceCore::_fullID, FULL_ID_LENGTH) != 0){
				yoda_update = 0;

				// Zjistim si o jake jde zarizeni
				if(DevList::get_short_id(&short_id, updating_full_id) != DEVLIST_OK){
					TOPIC_COMMANDS_INFO("commands: Yoda updatuje device - device not in DevList - %s\n", updating_full_id);
					DevList::unlock();
					return ERROR_CODE_COMMAND_UNKNOWN_FULLID;
				}
				TOPIC_COMMANDS_INFO("commands: Yoda updatuje device - short id = 0x%04X - %s\n", short_id, updating_full_id);


				// Podivat se na status - enumerated?
				if(DevList::get_state(&state, short_id) != DEVLIST_OK){
					TOPIC_COMMANDS_INFO("commands: chyba pri zjisteni device state - %d\n", state);
					DevList::unlock();
					return ERROR_CODE_COMMAND_INVALID_DEVICE_STATE;
				}
				if(!((state == DEV_STATE_ENUMERATED) || (state == DEV_STATE_TIMEOUT))){
					TOPIC_COMMANDS_INFO("commands: neplatny device state - %d\n", state);
					DevList::unlock();
					return ERROR_CODE_COMMAND_INVALID_DEVICE_STATE;
				}
			}

			DevList::unlock();

			// Prihodim 'update_state' do odpovedi
			if(yoda_update){
				json_object_outcomming["update_state"] = picojson::value((char*) "immediately");
			}else{
				json_object_outcomming["update_state"] = picojson::value((char*) "longTerm");
			}


			switch(component){
			case COMPONENT_FIRMWARE:
				if(yoda_update){

					/*
					 * for YODA firmware update just enable flashflag and bootloader will do the rest
					 * to start update process Homer must restart this device
					 */
					TOPIC_COMMANDS_INFO("commands: update - Yoda FW\n");
					// load structure with flashflag
					yoda_config_struct config;
					pom = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(yoda_config_struct));
					if(pom!=EXTMEM_OK){
						TOPIC_COMMANDS_ERROR("commands: update - extmem read error\n");
						return ERROR_CODE_EXTMEM_READ_ERROR;
					}
					// enable flashflag
					config.flashflag = 1;
					// save structure with flashflag
					pom = _extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(yoda_config_struct));
					if(pom!=EXTMEM_OK){
						TOPIC_COMMANDS_ERROR("commands: update - extmem write error\n");
						return ERROR_CODE_EXTMEM_WRITE_ERROR;
					}

					TOPIC_COMMANDS_INFO("commands: update - flashflag enabled\n");
					return ERROR_CODE_OK;

				}else{

					TOPIC_COMMANDS_INFO("commands: update - Device FW\n");
					// load binary info and pass to sender
					binary_struct bin_buffer;
					pom = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &bin_buffer, sizeof(binary_struct));
					if(pom!=EXTMEM_OK){
						TOPIC_COMMANDS_ERROR("commands: update - extmem read error");
						return ERROR_CODE_EXTMEM_READ_ERROR;
					}

					// todo: show binary structure informations

					// pass binary to sender
					// todo: pass the whole binary structure instead of size
					ByzanceCore::_sender->send_bin(bin_buffer.size, short_id, BIN_TYPE_FW);

					TOPIC_COMMANDS_INFO("commands: update - binary passed to sender\n");
					return ERROR_CODE_OK;
				}



			case COMPONENT_BOOTLOADER:

				// load buffer info
				binary_struct bin_buffer;
				pom = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &bin_buffer, sizeof(binary_struct));
				if(pom != EXTMEM_OK){
					TOPIC_COMMANDS_ERROR("commands: update - extmem read error");
					return ERROR_CODE_EXTMEM_READ_ERROR;
				}

				// todo: vypsat info o binarce

				// update yoda bootloader
				if(yoda_update){
					TOPIC_COMMANDS_INFO("commands: update: bootloader - Yoda\n");

					uint32_t cnt = 0;
					// todo: asi malloc a navratova hodnota z neho
					char ext_memory_buffer[ADDR_FLASH_DEVICE_PAGE_SIZE];

					cnt = bin_buffer.size/ADDR_FLASH_DEVICE_PAGE_SIZE;
					if(bin_buffer.size % ADDR_FLASH_DEVICE_PAGE_SIZE) cnt++;

					// todo: kontrola velikosti

					/*
					 * Erase current bootloader section
					 */
					TOPIC_COMMANDS_INFO("commands: update: bootloader - erase intmem 0x%08X-0x%08X\n", (uint32_t)ADDR_MCU_FLASH_START, (uint32_t)(ADDR_MCU_FLASH_START + bin_buffer.size));
					pom = _intmem->erase((uint32_t)ADDR_MCU_FLASH_START, (uint32_t)(ADDR_MCU_FLASH_START + bin_buffer.size));
					if(pom != INTMEM_OK){
						TOPIC_COMMANDS_ERROR("commands: update - intmem erase error");
						return ERROR_CODE_INTMEM_ERASE_ERROR;
					}

					/*
					 * Copy data from buffer to bootloader section
					 */
					for(uint32_t i = 0; i < cnt; i++){

						// load page from 'buffer' section and copy to 'bootloader' section
						pom += _extmem->read_data(EXTPART_BUFFER, i * ADDR_FLASH_DEVICE_PAGE_SIZE, ext_memory_buffer, ADDR_FLASH_DEVICE_PAGE_SIZE);
						if(pom != EXTMEM_OK){
							TOPIC_COMMANDS_ERROR("commands: update - extmem read error");
							return ERROR_CODE_EXTMEM_READ_ERROR;
						}
						pom += _intmem->write_data((uint32_t) ADDR_MCU_FLASH_START, i * ADDR_FLASH_DEVICE_PAGE_SIZE, (uint8_t*) ext_memory_buffer, ADDR_FLASH_DEVICE_PAGE_SIZE, false);
						if(pom != INTMEM_OK){
							TOPIC_COMMANDS_ERROR("commands: update - intmem write error");
							return ERROR_CODE_INTMEM_WRITE_ERROR;
						}

						TOPIC_COMMANDS_INFO("commands: update: bootloader - copied %8d KiB\n", (i + 1) * ADDR_FLASH_DEVICE_PAGE_SIZE);
					}

					/*
					 * Copy data from buffer section informations to bootloader section informations
					 */
					pom = _extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER, &bin_buffer, sizeof(binary_struct));
					if(pom != EXTMEM_OK){
						TOPIC_COMMANDS_ERROR("commands: update - extmem write error");
						return ERROR_CODE_EXTMEM_WRITE_ERROR;
					}

					return ERROR_CODE_OK;

				// update device bootloader
				}else{
					TOPIC_COMMANDS_INFO("commands: update: device bootloader - start\n");
					/*
					 * TODO: tady se Viktorovi předá celá struktura, ne jenom size
					 */
					ByzanceCore::_sender->send_bin(bin_buffer.size, short_id, BIN_TYPE_BOOT);
					TOPIC_COMMANDS_INFO("commands: update: device bootloader - pased to sender\n");
					return ERROR_CODE_OK;
				}


			case COMPONENT_BACKUP:

				// update yoda backup
				if(yoda_update){
					TOPIC_COMMANDS_INFO("commands: yoda updatuje svuj backup\n");

					uint32_t cnt = 0;
					char ext_memory_buffer[ADDR_FLASH_DEVICE_PAGE_SIZE];
					char pom;

					binary_struct bin_buffer;
					pom = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &bin_buffer, sizeof(binary_struct));
					if(pom != 0){
						TOPIC_COMMANDS_ERROR("ExtMem read error.\n");
						return ERROR_CODE_EXTMEM_READ_ERROR;
					}

					// Pokud jsou ve flasce nesmyslne velikosti obsahu univerzalniho sektoru, vymyslim nahradni reseni.
					if((bin_buffer.size == 0xFFFFFFFF) || (bin_buffer.size == 0) || (bin_buffer.size > EXTMEM_SPACE_BACKUP)){
						TOPIC_COMMANDS_WARNING("Invalid source size=0x%X\n", bin_buffer.size);
						bin_buffer.size = (EXTMEM_SPACE_BUFFER > EXTMEM_SPACE_BACKUP ? EXTMEM_SPACE_BACKUP : EXTMEM_SPACE_BUFFER); // Vezmu tu mensi, aby se to veslo.
					}
					TOPIC_COMMANDS_INFO("Binary size=%dB (max=%dB).\n", bin_buffer.size, EXTMEM_SPACE_BACKUP);


					// Spocitam si, na kolik dilu to budu ukladat.
					cnt = bin_buffer.size/ADDR_FLASH_DEVICE_PAGE_SIZE;
					if(bin_buffer.size % ADDR_FLASH_DEVICE_PAGE_SIZE) cnt++;


					// Promazu v extmem backup cast.
					uint32_t subsector_begin	= _extmem->calculate_subsector_index(EXTPART_YODA_BACKUP);
					uint32_t subsector_counter	= _extmem->calculate_subsector_index(EXTPART_YODA_BACKUP + bin_buffer.size) - _extmem->calculate_subsector_index(EXTPART_YODA_BACKUP) + 1;
					TOPIC_COMMANDS_DEBUG("Erase: %d sektoru od sektoru s cislem %d\n", subsector_counter, subsector_begin);
					pom =_extmem->erase_subsectors(subsector_begin, subsector_counter);
					if(pom != 0){
						TOPIC_COMMANDS_ERROR("ExtMem erase error.\n");
						return ERROR_CODE_EXTMEM_ERASE_ERROR;
					}

					// Nactu data z jedne casti a preulozim do druhe.
					for(uint32_t i = 0; i < cnt; i++){
						pom  = _extmem->read_data(EXTPART_BUFFER, i * ADDR_FLASH_DEVICE_PAGE_SIZE, ext_memory_buffer, ADDR_FLASH_DEVICE_PAGE_SIZE);
						pom += _extmem->write_data(EXTPART_YODA_BACKUP, i * ADDR_FLASH_DEVICE_PAGE_SIZE, (uint8_t*) ext_memory_buffer, ADDR_FLASH_DEVICE_PAGE_SIZE, false);
						if(pom != 0){
							TOPIC_COMMANDS_ERROR("ExtMem read error.\n");

							// At se neco nakopirovalo nebo ne, zapisu tam velikost nula, abych vedel, ze to nemam pouzit.
							//size_bin = 0;
							//pom  = _extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_SIZE, &size_bin, EXTMEM_SIZEOF_BACKUP_SIZE);
							// todo: zkusit korektne ukoncit kopirovani
							// todo: naplnit strukturu nulama a zapsat
							return ERROR_CODE_EXTMEM_WRITE_ERROR;
						}
						TOPIC_COMMANDS_INFO("Copied %8d KiB\n", (i + 1) * ADDR_FLASH_DEVICE_PAGE_SIZE);
					}

					pom = _extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &tmp_bin, sizeof(binary_struct));
					if(pom != 0){
						TOPIC_COMMANDS_ERROR("ExtMem write error.\n");
						return ERROR_CODE_EXTMEM_WRITE_ERROR;
					}
					TOPIC_COMMANDS_INFO("In backup saved %dB. Finished.\n", bin_buffer.size);
					return ERROR_CODE_OK;

				} else {
					// device nema moznost nahrat zalozni binarku, vratim chybu
					TOPIC_COMMANDS_ERROR("commands: device backup update not supported\n");
					return ERROR_CODE_COMMAND_DEVICE_BACKUP_FAILED;
				}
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
			json_object_outcomming["progress"] = picojson::value((double) progress);

			if(failed){
				return ERROR_CODE_TX_BASE_LVL;
			}else{
				return ERROR_CODE_OK;
			}
		} else {
			TOPIC_COMMANDS_ERROR("commands: unknown subtopic\n");
			return ERROR_CODE_UNKNOWN_TOPIC;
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
			return ERROR_CODE_MISSING_LABEL;
		}

		/*****************************************************
		 *     DEVICE -> ADD
		 *****************************************************/
		if (subtopic1.compare("add") == 0) {
			TOPIC_COMMANDS_INFO("commands: device/add\n");

			TOPIC_COMMANDS_TRACE("commands: device/add: devlist lock\n");
			if(DevList::lock() != DEVLIST_OK){
				TOPIC_COMMANDS_ERROR("commands: device/add devlist se nepodarilo zamknout, vracim error\n");
				return ERROR_CODE_GENERAL_ERROR;
			}

			char * full_id = (char*) json_data_incomming.get("deviceId").get<string>().c_str();

			// Pridam device a rovnou zkontroluju vysledek operace.
			if(DevList::add_device(NULL, full_id, 1) != DEVLIST_OK){
				TOPIC_COMMANDS_ERROR("commands: device/add: add failed\n");
				TOPIC_COMMANDS_TRACE("commands: device/add: devlist unlock\n");
				DevList::unlock();
				return ERROR_CODE_COMMAND_ADD_FAILED;
			}
			// Poresim jeste state zarizeni - muze byt enumerovano (atd), Homer ho smazanim natvrdo zakaze
			if((DevList::set_state(full_id, DEV_STATE_ADD) != DEVLIST_OK)){
				TOPIC_COMMANDS_ERROR("commands: device/add: set state failed (DevList err)\n");
				DevList::print();
				TOPIC_COMMANDS_TRACE("commands: device/add: devlist unlock\n");
				DevList::unlock();
				return ERROR_CODE_COMMAND_REMOVE_FAILED;
			}

			if((DevList::set_activity_cntr(full_id, 0) != DEVLIST_OK)){
				TOPIC_COMMANDS_ERROR("commands: device/add: set activity cntr failed (DevList err)\n");
				DevList::print();
				TOPIC_COMMANDS_TRACE("commands: device/add: devlist unlock\n");
				DevList::unlock();
				return ERROR_CODE_COMMAND_REMOVE_FAILED;
			}

			TOPIC_COMMANDS_TRACE("commands: device/add: devlist unlock\n");
			DevList::unlock();

			return ERROR_CODE_OK;


		/*****************************************************
		 *     DEVICE -> REMOVE
		 *****************************************************/
		} else if (subtopic1.compare("remove") == 0) {
			TOPIC_COMMANDS_TRACE("commands: yoda is requesting device/remove\n");

			TOPIC_COMMANDS_TRACE("commands: device/remove: devlist lock\n");
			if(DevList::lock() != DEVLIST_OK){
				TOPIC_COMMANDS_ERROR("commands: device/remove: devlist se nepodarilo zamknout, vracim error\n");
				return ERROR_CODE_GENERAL_ERROR;
			}

			char * full_id = (char*) json_data_incomming.get("deviceId").get<string>().c_str();
			TOPIC_COMMANDS_INFO("commands: remove: fullid=%s\n", full_id);
			if(DevList::remove_device(full_id, false, true) != DEVLIST_OK){
				TOPIC_COMMANDS_ERROR("commands: device/remove: failed (DevList err)\n");
				DevList::print();
				TOPIC_COMMANDS_TRACE("commands: device/remove: devlist unlock\n");
				DevList::unlock();
				return ERROR_CODE_COMMAND_REMOVE_FAILED;
			}

			StateEnum_TypeDef state;
			if((DevList::get_state(&state, full_id) != DEVLIST_OK)){
				TOPIC_COMMANDS_ERROR("commands: device/remove: get state failed (DevList err)\n");
				DevList::print();
				TOPIC_COMMANDS_TRACE("commands: device/remove: devlist unlock\n");
				DevList::unlock();
				return ERROR_CODE_COMMAND_REMOVE_FAILED;
			}

			// Mrtva zarizeni se ani nebudu pokouset deenumerovat, rovnou je smazu z pameti.
			//if((state == DEV_STATE_DEAD)  || (state == DEV_STATE_TIMEOUT) || (state == DEV_STATE_ALIVE) || (state == DEV_STATE_UNKNOWN) || (state == DEV_STATE_ADD) || (state == DEV_STATE_REMOVE)){
			if((state != DEV_STATE_ENUMERATED) && (state != DEV_STATE_DISCONNECTED)){
				TOPIC_COMMANDS_INFO("commands: device/remove: dead device - state = %d\n", state);
				if(DevList::set_state(full_id, DEV_STATE_DISCONNECTED) != DEVLIST_OK){
					TOPIC_COMMANDS_ERROR("commands: device/remove: set_state DEV_STATE_DISCONNECTED failed\n");
					DevList::print();
					TOPIC_COMMANDS_TRACE("commands: device/remove: devlist unlock\n");
					DevList::unlock();
					return ERROR_CODE_COMMAND_REMOVE_FAILED;
				}

				TOPIC_COMMANDS_TRACE("commands: device/remove: devlist unlock\n");
				DevList::unlock();
				return ERROR_CODE_OK;
			}


			// Poresim jeste state zarizeni - muze byt enumerovano (atd), Homer ho smazanim natvrdo zakaze
			if((DevList::set_state(full_id, DEV_STATE_REMOVE) != DEVLIST_OK)){
				TOPIC_COMMANDS_ERROR("commands: device/remove: set state failed (DevList err)\n");
				DevList::print();
				TOPIC_COMMANDS_TRACE("commands: device/remove: devlist unlock\n");
				DevList::unlock();
				return ERROR_CODE_COMMAND_REMOVE_FAILED;
			}
			if((DevList::set_activity_cntr(full_id, 0) != DEVLIST_OK)){
				TOPIC_COMMANDS_ERROR("commands: device/remove: set activity cntr failed (DevList err)\n");
				DevList::print();
				TOPIC_COMMANDS_TRACE("commands: device/remove: devlist unlock\n");
				DevList::unlock();
				return ERROR_CODE_COMMAND_REMOVE_FAILED;
			}

			TOPIC_COMMANDS_TRACE("commands: device/remove: devlist unlock\n");
			DevList::unlock();
			return ERROR_CODE_OK;

		/*****************************************************
		 *     DEVICE -> GET
		 *****************************************************/
		} else if (subtopic1.compare("get") == 0) {

			TOPIC_COMMANDS_TRACE("commands: device/get\n");

			TOPIC_COMMANDS_TRACE("commands: device/get: devlist lock\n");
			if(DevList::lock() != DEVLIST_OK){
				TOPIC_COMMANDS_ERROR("commands: device/get: devlist lock unsuccessful, return error\n");
				return ERROR_CODE_GENERAL_ERROR;
			}

			// argument má 24 bytů == očekávám pravděpodobně full id
			if((json_data_incomming.contains("deviceId") == true) && (strlen((char*)json_data_incomming.get("deviceId").get<string>().c_str()) == 24)){

				TOPIC_COMMANDS_INFO("commands: device/get: full id = %s\n", (char*)json_data_incomming.get("deviceId").get<string>().c_str());

				int16_t short_id = 0;
				char buffer[128];

				// chyba pri zjistovani
				if(DevList::get_short_id(&short_id, (char*)json_data_incomming.get("deviceId").get<string>().c_str()) != DEVLIST_OK){
					TOPIC_COMMANDS_ERROR("commands: device/get: unknown full id (DevList err)\n");
					TOPIC_COMMANDS_TRACE("commands: device/get: devlist lock\n");
					DevList::unlock();
					return ERROR_CODE_COMMAND_UNKNOWN_FULLID;
				} else {

					json_object_outcomming["full_id"] = picojson::value((char*)json_data_incomming.get("deviceId").get<string>().c_str());
					json_object_outcomming["short_id"] = picojson::value((double)short_id);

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
					json_object_outcomming["saved"] = picojson::value(saved);


					ItfEnum_TypeDef itf;
					if(DevList::get_itf(&itf, short_id) != DEVLIST_OK){
						TOPIC_COMMANDS_ERROR("commands: device/get: get_itf se pokazilo!!!!\n");
					}
					json_object_outcomming["interface"] = picojson::value((double) itf);

					StateEnum_TypeDef state;
					if(DevList::get_state(&state, short_id) != DEVLIST_OK){
						TOPIC_COMMANDS_ERROR("commands: device/get: get_state se pokazilo!!!!\n");
					}
					json_object_outcomming["state"] = picojson::value((double) state);

					// timeout cnt Tom nepotrebuje
					TOPIC_COMMANDS_TRACE("commands: device/get: devlist unlock\n");
					DevList::unlock();
					return ERROR_CODE_OK;
				}

			// Argument je typu index v textove podobe
			} else if((json_data_incomming.contains("device_count") == true)){

				TOPIC_COMMANDS_INFO("commands: device/get: cnt = %s\n", (char*)json_data_incomming.get("device_count").get<string>().c_str());

				char* full_id;
				int16_t short_id;

				// Vyctu si full id device podle predaneho indexu.
				if(DevList::get_full_id_at_index(&full_id, atoi((char*)json_data_incomming.get("device_count").get<string>().c_str())) != DEVLIST_OK){
					TOPIC_COMMANDS_ERROR("commands: device/get: unknown index %s (DevList err)\n",  atoi((char*)json_data_incomming.get("device_count").get<string>().c_str()));
					TOPIC_COMMANDS_TRACE("commands: device/get: devlist unlock\n");
					DevList::unlock();
					return ERROR_CODE_COMMAND_UNKNOWN_SHORTID;

				// device OK
				} else {
					if(DevList::get_short_id(&short_id, full_id) != DEVLIST_OK){
						TOPIC_COMMANDS_ERROR("commands: device/get: get short id err\n");
						TOPIC_COMMANDS_TRACE("commands: device/get: devlist unlock\n");
						DevList::unlock();
						return ERROR_CODE_COMMAND_UNKNOWN_SHORTID;
					}

					json_object_outcomming["full_id"] = picojson::value(full_id);
					json_object_outcomming["short_id"] = picojson::value((double)short_id);

					bool saved;
					DevList::is_saved(&saved, short_id);
					json_object_outcomming["saved"] = picojson::value(saved);

					ItfEnum_TypeDef itf;
					DevList::get_itf(&itf, short_id);
					json_object_outcomming["interface"] = picojson::value((double) itf);

					StateEnum_TypeDef state;
					DevList::get_state(&state, short_id);
					json_object_outcomming["state"] = picojson::value((double) state);

					TOPIC_COMMANDS_TRACE("commands: device/get: devlist unlock\n");
					DevList::unlock();
					return ERROR_CODE_OK;
				}

			// Jiny argument -> chyba.
			} else {
				TOPIC_COMMANDS_ERROR("commands: device/get: only JSON labels deviceId or device_count supported\n");
				TOPIC_COMMANDS_TRACE("commands: device/get: devlist unlock\n");
				DevList::unlock();
				return ERROR_CODE_COMMAND_UNKNOWN_FULLID;
			}
		} else {
			TOPIC_COMMANDS_ERROR("commands: device/get: unknown subtopic\n");

			return ERROR_CODE_UNKNOWN_TOPIC;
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

			/*****************************************************
			 *     ODESLÁNÍ ODPOVĚDI
			 *     jediná výjimka, kde se odpověď pošle
			 *     už při commandech
			 *****************************************************/
			message_struct msg_out;

			// serializace odpovědi
			json_object_outcomming["status"] = picojson::value("ok");
			string str = picojson::value(json_object_outcomming).serialize();
			TOPIC_COMMANDS_TRACE("commands: restart response len = %d\n", str.length());

			if(!str.empty()){
				message_struct msg_out;
				msg_out.payload = str.c_str();
				msg_out.topic+="command_out/";
				msg_out.topic+=subtopic1;
				TOPIC_COMMANDS_TRACE("commands: topic = %s, payload = %s\n", msg_out.topic.c_str(), msg_out.payload.c_str());

				ByzanceClient::send_yoda_message(&msg_out);
			}

			TOPIC_COMMANDS_INFO("commands: restarting\n");

			// wait to send response to homer
			Thread::wait(500);

			HAL_NVIC_SystemReset();

			return ERROR_CODE_OK;

		/*****************************************************
		 *     SYSTEM -> PING
		 *****************************************************/
		} else if (subtopic1.compare("ping") == 0) {

			TOPIC_COMMANDS_INFO("commands: system/ping\n");

			return ERROR_CODE_OK;

		} else {

			TOPIC_COMMANDS_ERROR("commands: unknown subtopic\n");
			return ERROR_CODE_UNKNOWN_TOPIC;
		}

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {

		TOPIC_COMMANDS_ERROR("commands: unknown subtopic\n");
		return ERROR_CODE_UNKNOWN_TOPIC;
	}

	TOPIC_COMMANDS_ERROR("commands: general error\n");
	return ERROR_CODE_GENERAL_ERROR;

}

#endif
