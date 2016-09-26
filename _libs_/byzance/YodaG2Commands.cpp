#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2Commands.h"

ExtMem *YodaG2Commands::_extmem;

void YodaG2Commands::init(ExtMem *extmem){
	_extmem = extmem;
}

uint32_t YodaG2Commands::process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming){

	ByzanceLogger::info("commands: callback\n");

	/*
	 * Následujících 5 skupin proměnných by mohly být spojené do jedné skupiny
	 *
	 * Tento přístup ale přináší možnost toho, že packety s firmwarem
	 * můžou chodit různě namíchané pro různé zařízení a aplikace proti tomu bude odolná
	 * a packety správně interpretuje
	 */

	static uint32_t yoda_firmware_crc_calculated;
	static uint32_t yoda_firmware_crc_expected;
	static uint32_t yoda_firmware_size;
	static uint32_t yoda_firmware_written;

	static uint32_t yoda_backup_crc_calculated;
	static uint32_t yoda_backup_crc_expected;
	static uint32_t yoda_backup_size;
	static uint32_t yoda_backup_written;

	static uint32_t yoda_bootloader_crc_calculated;
	static uint32_t yoda_bootloader_crc_expected;
	static uint32_t yoda_bootloader_size;
	static uint32_t yoda_bootloader_written;

	static uint32_t device_firmware_crc_calculated;
	static uint32_t device_firmware_crc_expected;
	static uint32_t device_firmware_size;
	static uint32_t device_firmware_written;

	static uint32_t device_bootloader_crc_calculated;
	static uint32_t device_bootloader_crc_expected;
	static uint32_t device_bootloader_size;
	static uint32_t device_bootloader_written;

	string subtopic0;
	string subtopic1;

	// rozparsuje nultý a první level subtopicu
	get_subtopic(subtopic_incomming.c_str(), subtopic0, 0);
	get_subtopic(subtopic_incomming.c_str(), subtopic1, 1);

	/*****************************************************
	 *
	 *     TOPIC UPLOAD
	 *
	 *****************************************************/
	if (subtopic0.compare("upload") == 0) {

		// ve všech subtopicech pod "upload" je povinný label component
		if(!json_data_incomming.contains("component")){

			ByzanceLogger::error("commands: missing label component\n");
			return ERROR_CODE_MISSING_LABEL;
		}

		Component_TypeDef component;

		/*
		 * rozparsuje komponentu
		 */
		if(json_data_incomming.get("component").get<string>().compare("yoda_firmware") == 0){
			component = COMPONENT_YODA_FIRMWARE;

		} else if(json_data_incomming.get("component").get<string>().compare("yoda_bootloader") == 0){
			component = COMPONENT_YODA_BOOTLOADER;

		} else if(json_data_incomming.get("component").get<string>().compare("yoda_backup") == 0){
			component = COMPONENT_YODA_BACKUP;

		} else if(json_data_incomming.get("component").get<string>().compare("device_firmware") == 0){
			component = COMPONENT_DEVICE_FIRMWARE;

		} else if(json_data_incomming.get("component").get<string>().compare("device_bootloader") == 0){
			component = COMPONENT_DEVICE_BOOTLOADER;

		} else {

			ByzanceLogger::error("commands: unknown component\n");
			return ERROR_CODE_COMMAND_UNKNOWN_COMPONENT;

		}

		/*****************************************************
		 *     UPLOAD -> START
		 *****************************************************/
		if (subtopic1.compare("start") == 0) {

			// povinný label size
			if(!json_data_incomming.contains("size")){

				ByzanceLogger::error("commands: missing label size\n");
				return ERROR_CODE_MISSING_LABEL;
			}

			uint32_t subsector_begin = 0;
			uint32_t subsector_counter = 0;

			switch(component)
			{

				/*****************************************************
				 *     UPLOAD -> START -> YODA FIRMWARE
				 *****************************************************/
				case COMPONENT_YODA_FIRMWARE:

					ByzanceLogger::info("commands: upload/start (yoda_firmware)\n");

					yoda_firmware_size = (uint32_t)round(json_data_incomming.get("size").get<double>());

					ByzanceLogger::debug("commands: receiving %d bytes of yoda_firmware\n", yoda_firmware_size);

					// yoda_firmware_size se zapisuje v upload -> end

					// crc je zatím nepovinný parametr
					if(json_data_incomming.contains("crc")){
						ByzanceLogger::debug("commands: expected yoda_firmware CRC = %u\n",(uint32_t)round(json_data_incomming.get("crc").get<double>()));
						yoda_firmware_crc_expected = (uint32_t)round(json_data_incomming.get("crc").get<double>());
					} else {
						yoda_firmware_crc_expected = 0;
					}

					yoda_firmware_crc_calculated	= 0;

					// promaže paměť
					subsector_begin		= _extmem->calculate_subsector_index(EXTPART_YODA_FIRMWARE);
					subsector_counter	= _extmem->calculate_subsector_index(EXTPART_YODA_FIRMWARE+yoda_firmware_size) - _extmem->calculate_subsector_index(EXTPART_YODA_FIRMWARE) + 1;
					ByzanceLogger::debug("commands: mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsector_counter, subsector_begin);
					_extmem->erase_subsectors(subsector_begin, subsector_counter);
					ByzanceLogger::debug("commands: smazano= %d\n", subsector_counter*_extmem->get_subsector_size());

					return ERROR_CODE_OK;

				/*****************************************************
				 *     UPLOAD -> START -> YODA_BOOTLOADER
				 *****************************************************/
				case COMPONENT_YODA_BOOTLOADER:

					ByzanceLogger::info("commands: upload/start (yoda_bootloader)\n");

					yoda_bootloader_size = (uint32_t)round(json_data_incomming.get("size").get<double>());

					ByzanceLogger::debug("commands: receiving %d bytes of yoda_bootloader\n", yoda_bootloader_size);

					// yoda_bootloader_size se zapisuje v upload -> end

					// crc je zatím nepovinný parametr
					if(json_data_incomming.contains("crc")){
						ByzanceLogger::debug("commands: expected yoda_bootloader CRC = %u\n",(uint32_t)round(json_data_incomming.get("crc").get<double>()));
						yoda_bootloader_crc_expected = (uint32_t)round(json_data_incomming.get("crc").get<double>());
					} else {
						yoda_bootloader_crc_expected = 0;
					}

					yoda_bootloader_crc_calculated	= 0;

					// promaže externí paměť
					// Yoda Bootloader a Device Botloader jsou (zatím) ve stejné části paměti
					subsector_begin		= _extmem->calculate_subsector_index(EXTPART_BOOTLOADER);
					subsector_counter	= _extmem->calculate_subsector_index(EXTPART_BOOTLOADER+yoda_bootloader_size) - _extmem->calculate_subsector_index(EXTPART_BOOTLOADER) + 1;
					ByzanceLogger::debug("commands: mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsector_counter, subsector_begin);
					_extmem->erase_subsectors(subsector_begin, subsector_counter);
					ByzanceLogger::debug("commands: smazano= %d\n", subsector_counter*_extmem->get_subsector_size());

					return ERROR_CODE_OK;

				/*****************************************************
				 *     UPLOAD -> START -> YODA_BACKUP
				 *****************************************************/
				case COMPONENT_YODA_BACKUP:

					ByzanceLogger::info("commands: upload/start (yoda_backup)\n");

					yoda_backup_size = (uint32_t)round(json_data_incomming.get("size").get<double>());

					ByzanceLogger::debug("commands: receiving %d bytes of yoda_backup\n", yoda_backup_size);

					// yoda_backup_size se zapisuje v upload -> end

					// crc je zatím nepovinný parametr
					if(json_data_incomming.contains("crc")){
						ByzanceLogger::debug("commands: expected yoda_backup CRC = %u\n",(uint32_t)round(json_data_incomming.get("crc").get<double>()));
						yoda_backup_crc_expected = (uint32_t)round(json_data_incomming.get("crc").get<double>());
					} else {
						yoda_backup_crc_expected = 0;
					}

					yoda_backup_crc_calculated	= 0;

					// promaže paměť
					subsector_begin		= _extmem->calculate_subsector_index(EXTPART_BACKUP_FIRMWARE);
					subsector_counter	= _extmem->calculate_subsector_index(EXTPART_BACKUP_FIRMWARE+yoda_backup_size) - _extmem->calculate_subsector_index(EXTPART_BACKUP_FIRMWARE) + 1;
					ByzanceLogger::debug("commands: mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsector_counter, subsector_begin);
					_extmem->erase_subsectors(subsector_begin, subsector_counter);
					ByzanceLogger::debug("commands: smazano= %d\n", subsector_counter*_extmem->get_subsector_size());

					return ERROR_CODE_OK;

				/*****************************************************
				 *     UPLOAD -> START -> DEVICE_FIRMWARE
				 *****************************************************/
				case COMPONENT_DEVICE_FIRMWARE:

					ByzanceLogger::info("commands: upload/start (device_firmware)\n");

					device_firmware_size = (uint32_t)round(json_data_incomming.get("size").get<double>());

					ByzanceLogger::debug("commands: receiving %d bytes of device_firmware\n", device_firmware_size);

					// device_firmware_size se zapisuje v upload -> end

					// crc je zatím nepovinný parametr
					if(json_data_incomming.contains("crc")){
						ByzanceLogger::debug("commands: expected device_firmware CRC = %u\n",(uint32_t)round(json_data_incomming.get("crc").get<double>()));
						device_firmware_crc_expected = (uint32_t)round(json_data_incomming.get("crc").get<double>());
					} else {
						device_firmware_crc_expected = 0;
					}

					device_firmware_crc_calculated	= 0;

					// promaže paměť
					subsector_begin		= _extmem->calculate_subsector_index(EXTPART_DEVICE_FIRMWARE);
					subsector_counter	= _extmem->calculate_subsector_index(EXTPART_DEVICE_FIRMWARE+device_firmware_size) - _extmem->calculate_subsector_index(EXTPART_DEVICE_FIRMWARE) + 1;
					ByzanceLogger::debug("commands: mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsector_counter, subsector_begin);
					_extmem->erase_subsectors(subsector_begin, subsector_counter);
					ByzanceLogger::debug("commands: smazano= %d\n", subsector_counter*_extmem->get_subsector_size());

					return ERROR_CODE_OK;

				/*****************************************************
				 *     UPLOAD -> START -> DEVICE_BOOTLOADER
				 *****************************************************/
				case COMPONENT_DEVICE_BOOTLOADER:

					ByzanceLogger::info("commands: upload/start (device_bootloader)\n");

					device_bootloader_size = (uint32_t)round(json_data_incomming.get("size").get<double>());

					ByzanceLogger::debug("commands: receiving %d bytes of device_bootloader\n", device_bootloader_size);

					// zapíše device_bootloader_size se zapisuje v upload -> end

					// crc je zatím nepovinný parametr
					if(json_data_incomming.contains("crc")){
						ByzanceLogger::debug("commands: expected device_bootloader CRC = %u\n",(uint32_t)round(json_data_incomming.get("crc").get<double>()));
						device_bootloader_crc_expected = (uint32_t)round(json_data_incomming.get("crc").get<double>());
					} else {
						device_bootloader_crc_expected = 0;
					}

					device_bootloader_crc_calculated	= 0;

					// promaže externí paměť
					// Yoda Bootloader a Device Botloader jsou (zatím) ve stejné části paměti
					subsector_begin		= _extmem->calculate_subsector_index(EXTPART_BOOTLOADER);
					subsector_counter	= _extmem->calculate_subsector_index(EXTPART_BOOTLOADER+device_bootloader_size) - _extmem->calculate_subsector_index(EXTPART_BOOTLOADER) + 1;
					ByzanceLogger::debug("commands: mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsector_counter, subsector_begin);
					_extmem->erase_subsectors(subsector_begin, subsector_counter);
					ByzanceLogger::debug("commands: smazano= %d\n", subsector_counter*_extmem->get_subsector_size());

					return ERROR_CODE_OK;
			}

			/*****************************************************
			 *     UPLOAD -> END
			 *****************************************************/
			} else if (subtopic1.compare("end") == 0) {

				switch(component)
				{
					/*****************************************************
					 *     UPLOAD -> END -> YODA FIRMWARE
					 *****************************************************/
					case COMPONENT_YODA_FIRMWARE:

						ByzanceLogger::info("commands: upload/end (yoda_firmware)\n");
						ByzanceLogger::debug("commands: yoda_firmware CRC expected = %u, calculated = %u\n", yoda_firmware_crc_expected, yoda_firmware_crc_calculated);

						// zapise CRC
						_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_FIRMWARE_CRC, &yoda_firmware_crc_calculated, EXTMEM_SIZEOF_YODA_FIRMWARE_CRC);

						// zapise yoda_firmware size
						_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_FIRMWARE_SIZE, &yoda_firmware_size, EXTMEM_SIZEOF_YODA_FIRMWARE_SIZE);

						return ERROR_CODE_OK;

					/*****************************************************
					 *     UPLOAD -> END -> YODA BOOTLOADER
					 *****************************************************/
					case COMPONENT_YODA_BOOTLOADER:

						ByzanceLogger::info("commands: upload/end (yoda_bootloader)\n");
						ByzanceLogger::debug("commands: yoda_bootloader CRC expected = %u, calculated = %u\n", yoda_bootloader_crc_expected, yoda_bootloader_crc_calculated);

						// zapise CRC
						_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BOOTLOADER_CRC, &yoda_bootloader_crc_calculated, EXTMEM_SIZEOF_YODA_BOOTLOADER_CRC);

						// zapise yoda_bootloader size
						_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BOOTLOADER_SIZE, (char*)&yoda_bootloader_size, EXTMEM_SIZEOF_YODA_BOOTLOADER_SIZE);

						return ERROR_CODE_OK;

					/*****************************************************
					 *     UPLOAD -> END -> YODA BACKUP
					 *****************************************************/
					case COMPONENT_YODA_BACKUP:

						ByzanceLogger::info("commands: upload/end (yoda_backup)\n");
						ByzanceLogger::debug("commands: yoda_backup CRC expected = %u, calculated = %u\n", yoda_backup_crc_expected, yoda_backup_crc_calculated);

						// zapise CRC
						_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BACKUP_CRC, &yoda_backup_crc_calculated, EXTMEM_SIZEOF_YODA_BACKUP_CRC);

						// zapise yoda_backup size
						_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BACKUP_SIZE, &yoda_backup_size, EXTMEM_SIZEOF_YODA_BACKUP_SIZE);

						return ERROR_CODE_OK;

					/*****************************************************
					 *     UPLOAD -> END -> DEVICE FIRMWARE
					 *****************************************************/
					case COMPONENT_DEVICE_FIRMWARE:

						ByzanceLogger::info("commands: upload/end (device_firmware)\n");
						ByzanceLogger::debug("commands: device_firmware CRC expected = %u, calculated = %u\n", device_firmware_crc_expected, device_firmware_crc_calculated);

						// zapise CRC
						_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVICE_FIRMWARE_CRC, &device_firmware_crc_calculated, EXTMEM_SIZEOF_DEVICE_FIRMWARE_CRC);

						// zapise device_firmware size
						_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVICE_FIRMWARE_SIZE, &device_firmware_size, EXTMEM_SIZEOF_DEVICE_FIRMWARE_SIZE);

						return ERROR_CODE_OK;

					/*****************************************************
					 *     UPLOAD -> END -> DEVICE BOOTLOADER
					 *****************************************************/
					case COMPONENT_DEVICE_BOOTLOADER:

						ByzanceLogger::info("commands: upload/end (device_bootloader)\n");
						ByzanceLogger::debug("commands: device_bootloader CRC expected = %u, calculated = %u\n", device_bootloader_crc_expected, device_bootloader_crc_calculated);

						// zapise CRC
						_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVICE_BOOTLOADER_CRC, &device_bootloader_crc_calculated, EXTMEM_SIZEOF_DEVICE_BOOTLOADER_CRC);

						// zapise device_bootloader size
						_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVICE_BOOTLOADER_SIZE, &device_bootloader_size, EXTMEM_SIZEOF_DEVICE_BOOTLOADER_SIZE);

						return ERROR_CODE_OK;
				}

			/*****************************************************
			 *     UPLOAD -> DATA
			 *****************************************************/
			} else if (subtopic1.compare("data") == 0) {

				ByzanceLogger::info("commands: upload/data\n");

				// povinný label part
				if(!json_data_incomming.contains("part") || !json_data_incomming.contains("size") || !json_data_incomming.contains("data") || !json_data_incomming.contains("crc")){

					ByzanceLogger::error("commands: missing label part or size or data or crc\n");

					return ERROR_CODE_MISSING_LABEL;
				}

				uint32_t part_index = 0;
				uint32_t part_size = 0;
				uint32_t part_crc_received = 0;
				uint32_t part_crc_calculated = 0;

				part_index	= (uint32_t)round(json_data_incomming.get("part").get<double>());
				part_size	= (uint32_t)round(json_data_incomming.get("size").get<double>());

				ByzanceLogger::info("commands: part_index = %d, part_size = %d\n", part_index, part_size);

				unsigned char decoded_buffer[1024];
				size_t decoded_size;

				if(mbedtls_base64_decode(decoded_buffer, sizeof(decoded_buffer), &decoded_size, (unsigned char*)json_data_incomming.get("data").get<string>().c_str(), part_size) == 0){

					ByzanceLogger::debug("commands: base64 decode ok, decoded_size = %d ***\n", decoded_size);

					// prepocita CRC konkretniho packetu
					for(uint32_t i=0; i<decoded_size; i++){
						part_crc_calculated+=decoded_buffer[i];
					}

					part_crc_received = (uint32_t)round(json_data_incomming.get("crc").get<double>());
					ByzanceLogger::debug("commands: part CRC received = 0x%08X, calculated = 0x%08X\n", part_crc_received, part_crc_calculated);

					if(part_crc_received==part_crc_calculated){

						ByzanceLogger::debug("commands: part CRC OK\n");

					} else {

						ByzanceLogger::error("commands: part CRC error\n");
						return ERROR_CODE_COMMAND_CRC_ERROR;
					}

				} else {

					ByzanceLogger::error("commands: base64 decode error\n");
					return ERROR_CODE_GENERAL_ERROR;

				}

				switch(component)
				{
					/*****************************************************
					 *     UPLOAD -> DATA -> YODA FIRMWARE
					 *****************************************************/
					case COMPONENT_YODA_FIRMWARE:

						ByzanceLogger::info("commands: receiving part %d of yoda_firmware with size %d\n", part_index, decoded_size);

						// zápis samotné binárky yoda firmware
						// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat, protože to se stalo v upload_start
						_extmem->write_data(EXTPART_YODA_FIRMWARE, yoda_firmware_written, (char*)decoded_buffer, decoded_size, false);
						yoda_firmware_written += decoded_size;

						yoda_firmware_crc_calculated += part_crc_calculated;

						ByzanceLogger::debug("commands: succesfully written %d bytes\n", yoda_firmware_written);

						return ERROR_CODE_OK;

					/*****************************************************
					 *     UPLOAD -> DATA -> YODA BOOTLOADER
					 *****************************************************/
					case COMPONENT_YODA_BOOTLOADER:

						ByzanceLogger::info("commands: receiving part %d of yoda_bootloader with size %d\n", part_index, decoded_size);

						// zápis samotné binárky yoda bootloaderu
						// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat, protože to se stalo v upload_start
						_extmem->write_data(EXTPART_BOOTLOADER, yoda_bootloader_written, (char*)decoded_buffer, decoded_size, false);
						yoda_bootloader_written += decoded_size;

						yoda_bootloader_crc_calculated += part_crc_calculated;

						ByzanceLogger::debug("commands: succesfully written %d bytes\n", yoda_bootloader_written);

						return ERROR_CODE_OK;

					/*****************************************************
					 *     UPLOAD -> DATA -> YODA BACKUP
					 *****************************************************/
					case COMPONENT_YODA_BACKUP:

						ByzanceLogger::info("commands: receiving part %d of yoda_backup with size %d\n", part_index, decoded_size);

						// zápis samotné binárky yoda backupu
						// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat, protože to se stalo v upload_start
						_extmem->write_data(EXTPART_BACKUP_FIRMWARE, yoda_backup_written, (char*)decoded_buffer, decoded_size, false);
						yoda_backup_written += decoded_size;

						yoda_backup_crc_calculated += part_crc_calculated;

						ByzanceLogger::debug("commands: succesfully written %d bytes\n", yoda_backup_written);

						return ERROR_CODE_OK;

					/*****************************************************
					 *     UPLOAD -> DATA -> DEVICE FIRMWARE
					*****************************************************/
					case COMPONENT_DEVICE_FIRMWARE:

						ByzanceLogger::info("commands: receiving part %d of device_firmware with size %d\n", part_index, decoded_size);

						// zápis samotné binárky device firmware
						// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat, protože to se stalo v upload_start
						_extmem->write_data(EXTPART_DEVICE_FIRMWARE, device_firmware_written, (char*)decoded_buffer, decoded_size, false);
						device_firmware_written += decoded_size;

						device_firmware_crc_calculated += part_crc_calculated;

						ByzanceLogger::debug("commands: succesfully written %d bytes\n", device_firmware_written);

						return ERROR_CODE_OK;

					/*****************************************************
					 *     UPLOAD -> DATA -> DEVICE BOOTLOADER
					 *****************************************************/
					case COMPONENT_DEVICE_BOOTLOADER:

						ByzanceLogger::info("commands: receiving part %d of device_bootloader with size %d\n", part_index, decoded_size);

						// zápis binárky device bootloaderu
						// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat, protože to se stalo v upload_start
						_extmem->write_data(EXTPART_BOOTLOADER, device_bootloader_written, (char*)decoded_buffer, decoded_size, false);
						device_bootloader_written += decoded_size;

						device_bootloader_crc_calculated += part_crc_calculated;

						ByzanceLogger::debug("commands: succesfully written %d bytes\n", device_bootloader_written);

						return ERROR_CODE_OK;

					}

			}

	/*****************************************************
	 *
	 *     TOPIC UPDATE
	 *
	 *****************************************************/
	} else if (subtopic0.compare("update") == 0) {

		// povinný label "component"
		if(!json_data_incomming.contains("component")){

			ByzanceLogger::error("commands: missing label component\n");

			return ERROR_CODE_MISSING_LABEL;
		}

		/*****************************************************
		 *     UPDATE -> YODA_FIRMWARE
		 *****************************************************/
		if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "yoda_firmware") == 0){
			ByzanceLogger::info("commands: update (yoda_firmware)\n");

			uint32_t yoda_firmware_size_extmem;

			// pro kontrolu precte yoda_firmware_size
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_FIRMWARE_SIZE, (char*)&yoda_firmware_size_extmem, EXTMEM_SIZEOF_YODA_FIRMWARE_SIZE);
			ByzanceLogger::debug("commands: update yoda_firmware_size = %d", yoda_firmware_size_extmem);

			// zapise flash_flag
			uint32_t flag = 1;
			_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_FLASHFLAG, (char*)&flag, EXTMEM_SIZEOF_FLASHFLAG);

			// po restartu MCU bootloader sám přesune binárku z externí paměti do interní

			return ERROR_CODE_OK;

		/*****************************************************
		 *     UPDATE -> YODA_BOOTLOADER
		*****************************************************/
		} else if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "yoda_bootloader") == 0){
			ByzanceLogger::info("commands: update (yoda_bootloader)\n");

			uint32_t yoda_bootloader_size_extmem;

			// pro kontrolu precte yoda_bootloader_size
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BOOTLOADER_SIZE, (char*)&yoda_bootloader_size_extmem, EXTMEM_SIZEOF_YODA_BOOTLOADER_SIZE);
			ByzanceLogger::debug("commands: update yoda_bootloader_size = %d", yoda_bootloader_size_extmem);

			// tady se updatuje yoda_bootloader

			return ERROR_CODE_OK;

		/*****************************************************
		 *     UPDATE -> YODA_BACKUP
		 *****************************************************/
		} else if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "yoda_backup") == 0){
			ByzanceLogger::info("commands: update (yoda_backup)\n");

			uint32_t yoda_backup_size_extmem;

			// pro kontrolu precte yoda_backup_size
			_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BACKUP_SIZE, (char*)&yoda_backup_size_extmem, EXTMEM_SIZEOF_YODA_BACKUP_SIZE);
			ByzanceLogger::debug("commands: update yoda_backup_size = %d", yoda_backup_size_extmem);

			// yoda_backup - co se děje v bootloaderu?

			return ERROR_CODE_OK;

		/*****************************************************
		 *     UPDATE -> DEVICE_BOOTLOADER
		*****************************************************/
		} else if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "device_bootloader") == 0){
			ByzanceLogger::info("commands: update (device_bootloader)\n");

			uint32_t device_bootloader_size_extmem;

			// pro kontrolu precte device_bootloader_size
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVICE_BOOTLOADER_SIZE, (char*)&device_bootloader_size_extmem, EXTMEM_SIZEOF_DEVICE_BOOTLOADER_SIZE);
			ByzanceLogger::debug("commands: update device_bootloader_size = %d", device_bootloader_size_extmem);

			// compulsory label 'device' is present
			if(!json_data_incomming.contains("device"))
			{
				ByzanceLogger::error("commands: missing label device\n");
				return ERROR_CODE_MISSING_LABEL;
			}

			return ERROR_CODE_OK;

		/*****************************************************
		 *     UPDATE -> DEVICE_FIRMWARE
		*****************************************************/
		} else if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "device_firmware") == 0){
			ByzanceLogger::info("commands: update (device_firmware)\n");

			uint32_t device_firmware_size_extmem;

			// pro kontrolu precte device_firmware_size
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVICE_FIRMWARE_SIZE, (char*)&device_firmware_size_extmem, EXTMEM_SIZEOF_DEVICE_FIRMWARE_SIZE);
			ByzanceLogger::debug("commands: update device_firmware_size = %d", device_firmware_size_extmem);

			// compulsory label 'device' is present
			if(!json_data_incomming.contains("device")){

				ByzanceLogger::error("commands: missing label device\n");
				return ERROR_CODE_MISSING_LABEL;
			}

			return ERROR_CODE_OK;
		}

	/*****************************************************
	 *
	 *     TOPIC DEVICE
	 *
	 *****************************************************/
	} else if (subtopic0.compare("device") == 0) {

		// ve všech třech následujících funkcích je povinný label "device".
		if(!json_data_incomming.contains("device")){

			ByzanceLogger::error("commands: missing label device\n");
			return ERROR_CODE_MISSING_LABEL;

		}

		/*****************************************************
		 *     DEVICE -> ADD
		 *****************************************************/
		if (subtopic1.compare("add") == 0) {

			ByzanceLogger::info("commands: device/add\n");

			int16_t short_id = 0;
			short_id = DevList::add_device((char*)json_data_incomming.get("device").get<string>().c_str(), 1);

			// error
			if(short_id<0){

				ByzanceLogger::error("commands: add failed\n");
				return ERROR_CODE_COMMAND_ADD_FAILED;
			}

			return ERROR_CODE_OK;


		/*****************************************************
		 *     DEVICE -> REMOVE
		 *****************************************************/
		} else if (subtopic1.compare("remove") == 0) {

			ByzanceLogger::info("commands: device/remove\n");

			int16_t res = 0;
			res = DevList::remove_device((char*)json_data_incomming.get("device").get<string>().c_str());

			// error
			if(res < 0){

				ByzanceLogger::error("commands: remove failed %d\n", res);
				return ERROR_CODE_COMMAND_REMOVE_FAILED;
			}

			return ERROR_CODE_OK;

		/*****************************************************
		 *     DEVICE -> GET
		 *****************************************************/
		} else if (subtopic1.compare("get") == 0) {

			ByzanceLogger::info("commands: device/get\n");

			// argument má 24 bytů == očekávám pravděpodobně full id
			if(json_data_incomming.get("device").get<string>().length()==24){

				ByzanceLogger::info("commands: expected full id = %s\n", (char*)json_data_incomming.get("device").get<string>().c_str());

				int16_t short_id = 0;
				short_id = DevList::get_short_id((char*)json_data_incomming.get("device").get<string>().c_str());

				char buffer[128];

				// chyba pri zjistovani
				if(short_id < 0){

					ByzanceLogger::error("commands: unknown full id\n");
					return ERROR_CODE_COMMAND_UNKNOWN_FULLID;

				} else {

					json_object_outcomming["full_id"] = picojson::value((char*)json_data_incomming.get("device").get<string>().c_str());
					json_object_outcomming["short_id"] = picojson::value((double)short_id);

					/*
					 * TODO: dodělat
					 */
					json_object_outcomming["saved"] = picojson::value(DevList::is_saved(short_id));
					json_object_outcomming["interface"] = picojson::value((double)DevList::get_itf(short_id));
					json_object_outcomming["state"] = picojson::value((double)DevList::get_state(short_id));

					// timeout cnt Tom nepotrebuje

					return ERROR_CODE_OK;
				}

			// argument má míň než 24 bytů == očekávám pravděpodobně short id
			} else if(json_data_incomming.get("device").get<string>().length()<24){

				char* full_id;
				int16_t short_id;
				short_id = atoi((char*)json_data_incomming.get("device").get<string>().c_str());

				ByzanceLogger::info("commands: expected short id = %d\n", short_id);

				full_id = DevList::get_full_id_at_index(short_id);

				// chyba device
				if(full_id==NULL){

					ByzanceLogger::error("commands: unknown short id\n");
					return ERROR_CODE_COMMAND_UNKNOWN_SHORTID;

				// device OK
				} else {
					json_object_outcomming["full_id"] = picojson::value(full_id);
					json_object_outcomming["short_id"] = picojson::value((double)short_id);

					/*
					* TODO: dodělat
					*/
					json_object_outcomming["saved"] = picojson::value(DevList::is_saved(short_id));
					json_object_outcomming["interface"] = picojson::value((double)DevList::get_itf(short_id));
					json_object_outcomming["state"] = picojson::value((double)DevList::get_itf(short_id));

					// timeout cnt Tom nepotrebuje

					return ERROR_CODE_OK;
				}

			// argument má víc než 24 bytů == chyba
			} else {

				ByzanceLogger::error("commands: unknown device id = %s, len = %d\n", (char*)json_data_incomming.get("device").get<string>().c_str(), (char*)json_data_incomming.get("device").get<string>().length());
				return ERROR_CODE_COMMAND_UNKNOWN_FULLID;

			}

		} else {

			ByzanceLogger::error("commands: unknown subtopic\n");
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

			ByzanceLogger::info("commands: system/restart\n");
			ByzanceLogger::info("commands: restarting\n");

			/*****************************************************
			 *     ODESLÁNÍ ODPOVĚDI
			 *     jediná výjimka, kde se odpověď pošle
			 *     už při commandech
			 *****************************************************/
			message_struct msg_out;

			// serializace odpovědi
			json_object_outcomming["status"] = picojson::value("ok");
			string str = picojson::value(json_object_outcomming).serialize();
			ByzanceLogger::info("commands: restart response len = %d\n", str.length());

			if(!str.empty()){
				message_struct msg_out;
				msg_out.payload = str.c_str();
				msg_out.topic+="command_out/";
				msg_out.topic+=subtopic1;
				ByzanceLogger::info("commands: topic = %s, payload = %s\n", msg_out.topic.c_str(), msg_out.payload.c_str());

				ByzanceClient::send_yoda_message(&msg_out);
			}

			Thread::wait(500);
			HAL_NVIC_SystemReset();

			return ERROR_CODE_OK;

		/*****************************************************
		 *     SYSTEM -> PING
		 *****************************************************/
		} else if (subtopic1.compare("ping") == 0) {

			ByzanceLogger::info("commands: system/ping\n");

			ByzanceLogger::debug("commands: ping\n");

			return ERROR_CODE_OK;

		} else {

			ByzanceLogger::error("commands: unknown subtopic\n");
			return ERROR_CODE_UNKNOWN_TOPIC;
		}

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {

		ByzanceLogger::error("commands: unknown subtopic\n");
		return ERROR_CODE_UNKNOWN_TOPIC;
	}

	ByzanceLogger::error("commands: general error\n");
	return ERROR_CODE_GENERAL_ERROR;

}

#endif
