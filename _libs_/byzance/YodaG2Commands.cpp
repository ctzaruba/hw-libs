#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2Commands.h"

void YodaG2Commands::process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming){

	ByzanceLogger::info("COMMANDS CALLBACK\n");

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

		// ve všech třech následujících funkcích je povinný label "component".
		if(json_data_incomming.contains("component")){

			Component_TypeDef component = COMPONENT_UNKNOWN;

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
				component = COMPONENT_UNKNOWN;

				ByzanceLogger::debug("*** ERROR: unknown component\n");
				json_object_outcomming["status"] = picojson::value("error");
				json_object_outcomming["error"] = picojson::value("unknown component");

				
			}

			/*****************************************************
			 *     UPLOAD -> START
			 *****************************************************/
			if (subtopic1.compare("start") == 0) {

				// povinný label size
				if(json_data_incomming.contains("size")){

					uint32_t subsector_begin = 0;
					uint32_t subsector_counter = 0;

					switch(component)
					{

						/*****************************************************
					 	 *     UPLOAD -> START -> YODA FIRMWARE
					 	 *****************************************************/
						case COMPONENT_YODA_FIRMWARE:

							ByzanceLogger::log("matched topic command/upload/start (yoda_firmware)\n");

							yoda_firmware_size = (uint32_t)round(json_data_incomming.get("size").get<double>());

							ByzanceLogger::debug("Receiving %d bytes of yoda_firmware\n", yoda_firmware_size);

							// yoda_firmware_size se zapisuje v upload -> end

							// crc je zatím nepovinný parametr
							if(json_data_incomming.contains("crc")){
								ByzanceLogger::debug("Expected yoda_firmware CRC = %u\n",(uint32_t)round(json_data_incomming.get("crc").get<double>()));
								yoda_firmware_crc_expected = (uint32_t)round(json_data_incomming.get("crc").get<double>());
							} else {
								yoda_firmware_crc_expected = 0;
							}

							yoda_firmware_crc_calculated	= 0;

							// promaže paměť
							subsector_begin		= Byzance::_extmem->calculate_subsector_index(EXTPART_YODA_FIRMWARE);
							subsector_counter	= Byzance::_extmem->calculate_subsector_index(EXTPART_YODA_FIRMWARE+yoda_firmware_size) - Byzance::_extmem->calculate_subsector_index(EXTPART_YODA_FIRMWARE) + 1;
							ByzanceLogger::debug("mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsector_counter, subsector_begin);
							Byzance::_extmem->erase_subsectors(subsector_begin, subsector_counter);
							ByzanceLogger::debug("smazano= %d\n", subsector_counter*Byzance::_extmem->get_subsector_size());

							json_object_outcomming["status"] = picojson::value("ok");

							break;

						/*****************************************************
						 *     UPLOAD -> START -> YODA_BOOTLOADER
						 *****************************************************/
						case COMPONENT_YODA_BOOTLOADER:

							ByzanceLogger::log("matched topic command/upload/start (yoda_bootloader)\n");

							yoda_bootloader_size = (uint32_t)round(json_data_incomming.get("size").get<double>());

							ByzanceLogger::debug("Receiving %d bytes of yoda_bootloader\n", yoda_bootloader_size);

							// yoda_bootloader_size se zapisuje v upload -> end

							// crc je zatím nepovinný parametr
							if(json_data_incomming.contains("crc")){
								ByzanceLogger::debug("Expected yoda_bootloader CRC = %u\n",(uint32_t)round(json_data_incomming.get("crc").get<double>()));
								yoda_bootloader_crc_expected = (uint32_t)round(json_data_incomming.get("crc").get<double>());
							} else {
								yoda_bootloader_crc_expected = 0;
							}

							yoda_bootloader_crc_calculated	= 0;

							// promaže externí paměť
							// Yoda Bootloader a Device Botloader jsou (zatím) ve stejné části paměti
							subsector_begin		= Byzance::_extmem->calculate_subsector_index(EXTPART_BOOTLOADER);
							subsector_counter	= Byzance::_extmem->calculate_subsector_index(EXTPART_BOOTLOADER+yoda_bootloader_size) - Byzance::_extmem->calculate_subsector_index(EXTPART_BOOTLOADER) + 1;
							ByzanceLogger::debug("mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsector_counter, subsector_begin);
							Byzance::_extmem->erase_subsectors(subsector_begin, subsector_counter);
							ByzanceLogger::debug("smazano= %d\n", subsector_counter*Byzance::_extmem->get_subsector_size());

							json_object_outcomming["status"] = picojson::value("ok");

							break;

						/*****************************************************
						 *     UPLOAD -> START -> YODA_BACKUP
						 *****************************************************/
						case COMPONENT_YODA_BACKUP:

							ByzanceLogger::log("matched topic command/upload/start (yoda_backup)\n");

							yoda_backup_size = (uint32_t)round(json_data_incomming.get("size").get<double>());

							ByzanceLogger::debug("Receiving %d bytes of yoda_backup\n", yoda_backup_size);

							// yoda_backup_size se zapisuje v upload -> end

							// crc je zatím nepovinný parametr
							if(json_data_incomming.contains("crc")){
								ByzanceLogger::debug("Expected yoda_backup CRC = %u\n",(uint32_t)round(json_data_incomming.get("crc").get<double>()));
								yoda_backup_crc_expected = (uint32_t)round(json_data_incomming.get("crc").get<double>());
							} else {
								yoda_backup_crc_expected = 0;
							}

							yoda_backup_crc_calculated	= 0;

							// promaže paměť
							subsector_begin		= Byzance::_extmem->calculate_subsector_index(EXTPART_BACKUP_FIRMWARE);
							subsector_counter	= Byzance::_extmem->calculate_subsector_index(EXTPART_BACKUP_FIRMWARE+yoda_backup_size) - Byzance::_extmem->calculate_subsector_index(EXTPART_BACKUP_FIRMWARE) + 1;
							ByzanceLogger::debug("mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsector_counter, subsector_begin);
							Byzance::_extmem->erase_subsectors(subsector_begin, subsector_counter);
							ByzanceLogger::debug("smazano= %d\n", subsector_counter*Byzance::_extmem->get_subsector_size());

							json_object_outcomming["status"] = picojson::value("ok");

							break;

						/*****************************************************
						 *     UPLOAD -> START -> DEVICE_FIRMWARE
						 *****************************************************/
						case COMPONENT_DEVICE_FIRMWARE:

							ByzanceLogger::log("matched topic command/upload/start (device_firmware)\n");

							device_firmware_size = (uint32_t)round(json_data_incomming.get("size").get<double>());

							ByzanceLogger::debug("Receiving %d bytes of device_firmware\n", device_firmware_size);

							// device_firmware_size se zapisuje v upload -> end

							// crc je zatím nepovinný parametr
							if(json_data_incomming.contains("crc")){
								ByzanceLogger::debug("Expected device_firmware CRC = %u\n",(uint32_t)round(json_data_incomming.get("crc").get<double>()));
								device_firmware_crc_expected = (uint32_t)round(json_data_incomming.get("crc").get<double>());
							} else {
								device_firmware_crc_expected = 0;
							}

							device_firmware_crc_calculated	= 0;

							// promaže paměť
							subsector_begin		= Byzance::_extmem->calculate_subsector_index(EXTPART_DEVICE_FIRMWARE);
							subsector_counter	= Byzance::_extmem->calculate_subsector_index(EXTPART_DEVICE_FIRMWARE+device_firmware_size) - Byzance::_extmem->calculate_subsector_index(EXTPART_DEVICE_FIRMWARE) + 1;
							ByzanceLogger::debug("mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsector_counter, subsector_begin);
							Byzance::_extmem->erase_subsectors(subsector_begin, subsector_counter);
							ByzanceLogger::debug("smazano= %d\n", subsector_counter*Byzance::_extmem->get_subsector_size());

							json_object_outcomming["status"] = picojson::value("ok");

							break;

						/*****************************************************
						 *     UPLOAD -> START -> DEVICE_BOOTLOADER
						 *****************************************************/
						case COMPONENT_DEVICE_BOOTLOADER:

							ByzanceLogger::log("matched topic command/upload/start (device_bootloader)\n");

							device_bootloader_size = (uint32_t)round(json_data_incomming.get("size").get<double>());

							ByzanceLogger::debug("Receiving %d bytes of device_bootloader\n", device_bootloader_size);

							// zapíše device_bootloader_size se zapisuje v upload -> end

							// crc je zatím nepovinný parametr
							if(json_data_incomming.contains("crc")){
								ByzanceLogger::debug("Expected device_bootloader CRC = %u\n",(uint32_t)round(json_data_incomming.get("crc").get<double>()));
								device_bootloader_crc_expected = (uint32_t)round(json_data_incomming.get("crc").get<double>());
							} else {
								device_bootloader_crc_expected = 0;
							}

							device_bootloader_crc_calculated	= 0;

							// promaže externí paměť
							// Yoda Bootloader a Device Botloader jsou (zatím) ve stejné části paměti
							subsector_begin		= Byzance::_extmem->calculate_subsector_index(EXTPART_BOOTLOADER);
							subsector_counter	= Byzance::_extmem->calculate_subsector_index(EXTPART_BOOTLOADER+device_bootloader_size) - Byzance::_extmem->calculate_subsector_index(EXTPART_BOOTLOADER) + 1;
							ByzanceLogger::debug("mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsector_counter, subsector_begin);
							Byzance::_extmem->erase_subsectors(subsector_begin, subsector_counter);
							ByzanceLogger::debug("smazano= %d\n", subsector_counter*Byzance::_extmem->get_subsector_size());

							json_object_outcomming["status"] = picojson::value("ok");

							break;

						/*****************************************************
						 *     UPLOAD -> START -> DEFAULT (ERROR)
						*****************************************************/
						default:
							ByzanceLogger::debug("*** ERROR: unknown component\n");
							json_object_outcomming["status"] = picojson::value("error");
							json_object_outcomming["error"] = picojson::value("unknown component");
							
					}

				// chybí label size
				} else {
					ByzanceLogger::debug("*** ERROR: missing label 'size'\n");
					json_object_outcomming["status"] = picojson::value("error");
					json_object_outcomming["error"] = picojson::value("missing label 'size'");
					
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

						ByzanceLogger::log("matched topic command/upload/end (yoda_firmware)\n");
						ByzanceLogger::log("yoda_firmware CRC expected = %u, calculated = %u\n", yoda_firmware_crc_expected, yoda_firmware_crc_calculated);

						// zapise CRC
						Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_FIRMWARE_CRC, &yoda_firmware_crc_calculated, EXTMEM_SIZEOF_YODA_FIRMWARE_CRC);

						// zapise yoda_firmware size
						Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_FIRMWARE_SIZE, &yoda_firmware_size, EXTMEM_SIZEOF_YODA_FIRMWARE_SIZE);

						json_object_outcomming["status"] = picojson::value("ok");

						break;

					/*****************************************************
					 *     UPLOAD -> END -> YODA BOOTLOADER
					 *****************************************************/
					case COMPONENT_YODA_BOOTLOADER:

						ByzanceLogger::log("matched topic command/upload/end (yoda_bootloader)\n");
						ByzanceLogger::log("yoda_bootloader CRC expected = %u, calculated = %u\n", yoda_bootloader_crc_expected, yoda_bootloader_crc_calculated);

						// zapise CRC
						Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BOOTLOADER_CRC, &yoda_bootloader_crc_calculated, EXTMEM_SIZEOF_YODA_BOOTLOADER_CRC);

						// zapise yoda_bootloader size
						Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BOOTLOADER_SIZE, (char*)&yoda_bootloader_size, EXTMEM_SIZEOF_YODA_BOOTLOADER_SIZE);

						json_object_outcomming["status"] = picojson::value("ok");

						break;

					/*****************************************************
					 *     UPLOAD -> END -> YODA BACKUP
					 *****************************************************/
					case COMPONENT_YODA_BACKUP:

						ByzanceLogger::log("matched topic command/upload/end (yoda_backup)\n");
						ByzanceLogger::log("yoda_backup CRC expected = %u, calculated = %u\n", yoda_backup_crc_expected, yoda_backup_crc_calculated);

						// zapise CRC
						Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BACKUP_CRC, &yoda_backup_crc_calculated, EXTMEM_SIZEOF_YODA_BACKUP_CRC);

						// zapise yoda_backup size
						Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BACKUP_SIZE, &yoda_backup_size, EXTMEM_SIZEOF_YODA_BACKUP_SIZE);

						json_object_outcomming["status"] = picojson::value("ok");

						break;

					/*****************************************************
					 *     UPLOAD -> END -> DEVICE FIRMWARE
					 *****************************************************/
					case COMPONENT_DEVICE_FIRMWARE:

						ByzanceLogger::log("matched topic command/upload/end (device_firmware)\n");
						ByzanceLogger::log("device_firmware CRC expected = %u, calculated = %u\n", device_firmware_crc_expected, device_firmware_crc_calculated);

						// zapise CRC
						Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVICE_FIRMWARE_CRC, &device_firmware_crc_calculated, EXTMEM_SIZEOF_DEVICE_FIRMWARE_CRC);

						// zapise device_firmware size
						Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVICE_FIRMWARE_SIZE, &device_firmware_size, EXTMEM_SIZEOF_DEVICE_FIRMWARE_SIZE);

						json_object_outcomming["status"] = picojson::value("ok");

						break;

					/*****************************************************
					 *     UPLOAD -> END -> DEVICE BOOTLOADER
					 *****************************************************/
					case COMPONENT_DEVICE_BOOTLOADER:

						ByzanceLogger::log("matched topic command/upload/end (device_bootloader)\n");
						ByzanceLogger::log("device_bootloader CRC expected = %u, calculated = %u\n", device_bootloader_crc_expected, device_bootloader_crc_calculated);

						// zapise CRC
						Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVICE_BOOTLOADER_CRC, &device_bootloader_crc_calculated, EXTMEM_SIZEOF_DEVICE_BOOTLOADER_CRC);

						// zapise device_bootloader size
						Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVICE_BOOTLOADER_SIZE, &device_bootloader_size, EXTMEM_SIZEOF_DEVICE_BOOTLOADER_SIZE);

						json_object_outcomming["status"] = picojson::value("ok");

						break;

					/*****************************************************
					 *     UPLOAD -> END -> DEFAULT (ERROR)
					 *****************************************************/
					default:

						ByzanceLogger::error("*** ERROR: unknown component\n");
						json_object_outcomming["status"] = picojson::value("error");
						json_object_outcomming["error"] = picojson::value("unknown component");
						
				}

			/*****************************************************
			 *     UPLOAD -> DATA
			 *****************************************************/
			} else if (subtopic1.compare("data") == 0) {

				ByzanceLogger::log("matched topic command/upload/data\n");

				// povinný label part
				if(json_data_incomming.contains("part") && json_data_incomming.contains("size") && json_data_incomming.contains("data") && json_data_incomming.contains("crc")){
					json_object_outcomming["status"] = picojson::value("ok");

					uint32_t part_index = 0;
					uint32_t part_size = 0;
					uint32_t part_crc_received = 0;
					uint32_t part_crc_calculated = 0;

					part_index	= (uint32_t)round(json_data_incomming.get("part").get<double>());
					part_size	= (uint32_t)round(json_data_incomming.get("size").get<double>());

					ByzanceLogger::log("part_index = %d, part_size = %d\n", part_index, part_size);

					unsigned char decoded_buffer[1024];
					size_t decoded_size;

					if(mbedtls_base64_decode(decoded_buffer, sizeof(decoded_buffer), &decoded_size, (unsigned char*)json_data_incomming.get("data").get<string>().c_str(), part_size) == 0){

						ByzanceLogger::debug("**** DECODE OK, decoded_size = %d ***\n", decoded_size);

						// prepocita CRC konkretniho packetu
						for(uint32_t i=0; i<decoded_size; i++){
							part_crc_calculated+=decoded_buffer[i];
						}

						part_crc_received = (uint32_t)round(json_data_incomming.get("crc").get<double>());
						ByzanceLogger::debug("Part CRC received = 0x%08X, calculated = 0x%08X\n", part_crc_received, part_crc_calculated);

						if(part_crc_received==part_crc_calculated){
							ByzanceLogger::info("Part CRC OK\n");

						} else {

							ByzanceLogger::error("Part CRC ERROR\n");
							json_object_outcomming["status"] = picojson::value("error");
							json_object_outcomming["error"] = picojson::value("unknown component");
							return;
						}

					} else {

						ByzanceLogger::error("**** DECODE ERROR ***\n");
						
					}

					switch(component)
					{
						/*****************************************************
					 	 *     UPLOAD -> DATA -> YODA FIRMWARE
					 	 *****************************************************/
						case COMPONENT_YODA_FIRMWARE:

							ByzanceLogger::log("Receiving part %d of yoda_firmware with size %d\n", part_index, decoded_size);

							// zápis samotné binárky yoda firmware
							// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat, protože to se stalo v upload_start
							Byzance::_extmem->write_data(EXTPART_YODA_FIRMWARE, yoda_firmware_written, (char*)decoded_buffer, decoded_size, false);
							yoda_firmware_written += decoded_size;

							yoda_firmware_crc_calculated += part_crc_calculated;

							ByzanceLogger::log("Succesfully written %d bytes\n", yoda_firmware_written);

							json_object_outcomming["status"] = picojson::value("ok");

							break;

						/*****************************************************
						 *     UPLOAD -> DATA -> YODA BOOTLOADER
						 *****************************************************/
						case COMPONENT_YODA_BOOTLOADER:

							ByzanceLogger::log("Receiving part %d of yoda_bootloader with size %d\n", part_index, decoded_size);

							// zápis samotné binárky yoda bootloaderu
							// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat, protože to se stalo v upload_start
							Byzance::_extmem->write_data(EXTPART_BOOTLOADER, yoda_bootloader_written, (char*)decoded_buffer, decoded_size, false);
							yoda_bootloader_written += decoded_size;

							yoda_bootloader_crc_calculated += part_crc_calculated;

							ByzanceLogger::log("Succesfully written %d bytes\n", yoda_bootloader_written);

							json_object_outcomming["status"] = picojson::value("ok");

							break;

						/*****************************************************
						 *     UPLOAD -> DATA -> YODA BACKUP
						 *****************************************************/
						case COMPONENT_YODA_BACKUP:

							ByzanceLogger::log("Receiving part %d of yoda_backup with size %d\n", part_index, decoded_size);

							// zápis samotné binárky yoda backupu
							// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat, protože to se stalo v upload_start
							Byzance::_extmem->write_data(EXTPART_BACKUP_FIRMWARE, yoda_backup_written, (char*)decoded_buffer, decoded_size, false);
							yoda_backup_written += decoded_size;

							yoda_backup_crc_calculated += part_crc_calculated;

							ByzanceLogger::log("Succesfully written %d bytes\n", yoda_backup_written);

							json_object_outcomming["status"] = picojson::value("ok");

							break;

						/*****************************************************
						 *     UPLOAD -> DATA -> DEVICE FIRMWARE
						*****************************************************/
						case COMPONENT_DEVICE_FIRMWARE:

							ByzanceLogger::log("Receiving part %d of device_firmware with size %d\n", part_index, decoded_size);

							// zápis samotné binárky device firmware
							// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat, protože to se stalo v upload_start
							Byzance::_extmem->write_data(EXTPART_DEVICE_FIRMWARE, device_firmware_written, (char*)decoded_buffer, decoded_size, false);
							device_firmware_written += decoded_size;

							device_firmware_crc_calculated += part_crc_calculated;

							ByzanceLogger::log("Succesfully written %d bytes\n", device_firmware_written);

							json_object_outcomming["status"] = picojson::value("ok");

							break;

						/*****************************************************
						 *     UPLOAD -> DATA -> DEVICE BOOTLOADER
						 *****************************************************/
						case COMPONENT_DEVICE_BOOTLOADER:

							ByzanceLogger::log("Receiving part %d of device_bootloader with size %d\n", part_index, decoded_size);

							// zápis binárky device bootloaderu
							// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat, protože to se stalo v upload_start
							Byzance::_extmem->write_data(EXTPART_BOOTLOADER, device_bootloader_written, (char*)decoded_buffer, decoded_size, false);
							device_bootloader_written += decoded_size;

							device_bootloader_crc_calculated += part_crc_calculated;

							ByzanceLogger::log("Succesfully written %d bytes\n", device_bootloader_written);

							json_object_outcomming["status"] = picojson::value("ok");

							break;

						/*****************************************************
						 *     UPLOAD -> DATA -> DEFAULT (ERROR)
						 *****************************************************/
						default:

							ByzanceLogger::error("*** ERROR: unknown component\n");
							json_object_outcomming["status"] = picojson::value("error");
							json_object_outcomming["error"] = picojson::value("unknown component");
							
					}

				// chybí nektery z labelu "part, data, size"
				} else {
					ByzanceLogger::error("*** ERROR: some of labels are missing\n");
					json_object_outcomming["status"] = picojson::value("error");
					json_object_outcomming["error"] = picojson::value("some of labels are missing");
					
				}

			}

		// missing label 'component'
		} else {
	    	ByzanceLogger::debug("*** ERROR: missing label 'component'\n");
	    	json_object_outcomming["status"] = picojson::value("error");
	    	json_object_outcomming["error"] = picojson::value("missing label 'component'");
	    	
		}

	/*****************************************************
	 *
	 *     TOPIC UPDATE
	 *
	 *****************************************************/
	} else if (subtopic0.compare("update") == 0) {

		// povinný label "component"
		if(json_data_incomming.contains("component")){

			/*****************************************************
			 *     UPDATE -> YODA_FIRMWARE
			 *****************************************************/
			if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "yoda_firmware") == 0){
				ByzanceLogger::log("matched topic command/update (yoda_firmware)\n");

				uint32_t yoda_firmware_size_extmem;

				// pro kontrolu precte yoda_firmware_size
				Byzance::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_FIRMWARE_SIZE, (char*)&yoda_firmware_size_extmem, EXTMEM_SIZEOF_YODA_FIRMWARE_SIZE);
				ByzanceLogger::debug("update yoda_firmware_size = %d", yoda_firmware_size_extmem);

				// zapise flash_flag
				uint32_t flag = 1;
				Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_FLASHFLAG, (char*)&flag, EXTMEM_SIZEOF_FLASHFLAG);

				// po restartu MCU bootloader sám přesune binárku z externí paměti do interní

				json_object_outcomming["status"] = picojson::value("ok");

			/*****************************************************
			 *     UPDATE -> YODA_BOOTLOADER
			*****************************************************/
			} else if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "yoda_bootloader") == 0){
				ByzanceLogger::log("matched topic command/update (yoda_bootloader)\n");

				uint32_t yoda_bootloader_size_extmem;

				// pro kontrolu precte yoda_bootloader_size
				Byzance::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BOOTLOADER_SIZE, (char*)&yoda_bootloader_size_extmem, EXTMEM_SIZEOF_YODA_BOOTLOADER_SIZE);
				ByzanceLogger::debug("update yoda_bootloader_size = %d", yoda_bootloader_size_extmem);

				json_object_outcomming["status"] = picojson::value("ok");

				// tady se updatuje yoda_bootloader

			/*****************************************************
			 *     UPDATE -> YODA_BACKUP
			 *****************************************************/
			} else if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "yoda_backup") == 0){
				ByzanceLogger::log("matched topic command/update (yoda_backup)\n");

				uint32_t yoda_backup_size_extmem;

				// pro kontrolu precte yoda_backup_size
				Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BACKUP_SIZE, (char*)&yoda_backup_size_extmem, EXTMEM_SIZEOF_YODA_BACKUP_SIZE);
				ByzanceLogger::debug("update yoda_backup_size = %d", yoda_backup_size_extmem);

				json_object_outcomming["status"] = picojson::value("ok");

				// yoda_backup - co se děje v bootloaderu?

			/*****************************************************
			 *     UPDATE -> DEVICE_BOOTLOADER
			*****************************************************/
			} else if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "device_bootloader") == 0){
				ByzanceLogger::log("matched topic command/update (device_bootloader)\n");

				uint32_t device_bootloader_size_extmem;

				// pro kontrolu precte device_bootloader_size
				Byzance::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVICE_BOOTLOADER_SIZE, (char*)&device_bootloader_size_extmem, EXTMEM_SIZEOF_DEVICE_BOOTLOADER_SIZE);
				ByzanceLogger::debug("update device_bootloader_size = %d", device_bootloader_size_extmem);

				// compulsory label 'device' is present
				if(json_data_incomming.contains("device"))
				{
					json_object_outcomming["status"] = picojson::value("ok");
				}

				// compulsory label 'device' is missing
				else
				{
					ByzanceLogger::error("*** ERROR: missing label 'device'\n");
					json_object_outcomming["status"] = picojson::value("error");
					json_object_outcomming["error"] = picojson::value("missing label 'device'");
				}

			/*****************************************************
			 *     UPDATE -> DEVICE_FIRMWARE
			*****************************************************/
			} else if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "device_firmware") == 0){
				ByzanceLogger::log("matched topic command/update (device_firmware)\n");

				uint32_t device_firmware_size_extmem;

				// pro kontrolu precte device_firmware_size
				Byzance::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVICE_FIRMWARE_SIZE, (char*)&device_firmware_size_extmem, EXTMEM_SIZEOF_DEVICE_FIRMWARE_SIZE);
				ByzanceLogger::debug("update device_firmware_size = %d", device_firmware_size_extmem);

				// compulsory label 'device' is present
				if(json_data_incomming.contains("device"))
				{
					json_object_outcomming["status"] = picojson::value("ok");
				}

				// compulsory label 'device' is missing
				else
				{
					ByzanceLogger::error("*** ERROR: missing label 'device'\n");
					json_object_outcomming["status"] = picojson::value("error");
					json_object_outcomming["error"] = picojson::value("missing label 'device'");
				}

			/*****************************************************
			 *     UPDATE -> DEFAULT (ERROR)
			*****************************************************/
			} else {
				ByzanceLogger::error("*** ERROR: unknown component\n");
				json_object_outcomming["status"] = picojson::value("error");
				json_object_outcomming["error"] = picojson::value("unknown component");
			}

			json_object_outcomming["status"] = picojson::value("ok");

		// chybí jeden z povinných labelů
		} else {
	    	ByzanceLogger::debug("*** ERROR: missing label 'component'\n");
	    	json_object_outcomming["status"] = picojson::value("error");
	    	json_object_outcomming["error"] = picojson::value("missing labels");
		}

	/*****************************************************
	 *
	 *     TOPIC DEVICE
	 *
	 *****************************************************/
	} else if (subtopic0.compare("device") == 0) {

		// ve všech třech následujících funkcích je povinný label "device".
		if(json_data_incomming.contains("device")){

			/*****************************************************
			 *     DEVICE -> ADD
			 *****************************************************/
			if (subtopic1.compare("add") == 0) {

				ByzanceLogger::log("matched topic command/device/add\n");

				int16_t short_id = 0;
				//short_id = Byzance::_dev_list->add_device((char*)json_data_incomming.get("device").get<string>().c_str(), 1);
	//FIXME				//short_id = Byzance::_pBus->get_dev_list()->add_device((char*)json_data_incomming.get("device").get<string>().c_str(), 1);


				// error
				if(short_id<0){
					ByzanceLogger::debug("Adding device %s failed\n", (char*)json_data_incomming.get("device").get<string>().c_str());
					json_object_outcomming["status"] = picojson::value("error");
					json_object_outcomming["error"] = picojson::value("add failed");

				// adding successful
				} else {
					ByzanceLogger::debug("Adding device %s sucessed, short id = %d\n", (char*)json_data_incomming.get("device").get<string>().c_str(), short_id);

					// todo: sem ještě přidat kontrolu, jestli zařízení už existuje, nebo neexistovalo a přidává se jako nové
					json_object_outcomming["status"] = picojson::value("ok");
					json_object_outcomming["result"] = picojson::value("new");
				}

			/*****************************************************
			 *     DEVICE -> REMOVE
			 *****************************************************/
			} else if (subtopic1.compare("remove") == 0) {

				ByzanceLogger::log("matched topic command/device/remove\n");

				int16_t res = 0;
				//res = Byzance::_dev_list->remove_device((char*)json_data_incomming.get("device").get<string>().c_str());
//FIXME				//res = Byzance::_pBus->get_dev_list()->remove_device((char*)json_data_incomming.get("device").get<string>().c_str());

				// error
				if(res<=0){
					ByzanceLogger::debug("Removing device %s failed\n", json_data_incomming.get("device").get<string>().c_str());
					json_object_outcomming["status"] = picojson::value("error");
					json_object_outcomming["error"] = picojson::value("remove failed");

				} else {
					ByzanceLogger::debug("Removing device %s sucessed\n", json_data_incomming.get("device").get<string>().c_str());
					json_object_outcomming["status"] = picojson::value("ok");
					json_object_outcomming["result"] = picojson::value("removed");

				}

			/*****************************************************
			 *     DEVICE -> GET
			 *****************************************************/
			} else if (subtopic1.compare("get") == 0) {

				ByzanceLogger::log("matched topic command/device/get\n");

				// argument má 24 bytů == očekávám pravděpodobně full id
				if(json_data_incomming.get("device").get<string>().length()==24){

					int16_t short_id = 0;
					//short_id = Byzance::_dev_list->get_short_id((char*)json_data_incomming.get("device").get<string>().c_str());
//FIXME					//short_id = Byzance::_pBus->get_dev_list()->get_short_id((char*)json_data_incomming.get("device").get<string>().c_str());


					char buffer[128];

					// chyba pri zjistovani
					if(short_id<0){
						ByzanceLogger::debug("unknown GET full id\n");
						json_object_outcomming["status"] = picojson::value("error");
						json_object_outcomming["error"] = picojson::value("unknown full id");

					} else {

						json_object_outcomming["status"] = picojson::value("ok");
						json_object_outcomming["full_id"] = picojson::value((char*)json_data_incomming.get("device").get<string>().c_str());
						sprintf(buffer, "%d", short_id);
						json_object_outcomming["short_id"] = picojson::value(buffer);
						/*
						 * TODO: dodělat saved
						 */
						json_object_outcomming["saved"] = picojson::value("true");
					}

				// argument má míň než 24 bytů == očekávám pravděpodobně short id
				} else if(json_data_incomming.get("device").get<string>().length()<24){

					char* full_id;
					int16_t index;
					index = atoi((char*)json_data_incomming.get("device").get<string>().c_str());

					//full_id = Byzance::_dev_list->get_full_id_at_index(index);
//FIXME					//full_id = Byzance::_pBus->get_dev_list()->get_full_id_at_index(index);


					// chyba device
					if(full_id==NULL){
						ByzanceLogger::debug("unknown GET short id\n");
						json_object_outcomming["status"] = picojson::value("error");
						json_object_outcomming["error"] = picojson::value("unknown short id");
					// device OK
					} else {
						json_object_outcomming["status"] = picojson::value("ok");
						json_object_outcomming["full_id"] = picojson::value(full_id);
						json_object_outcomming["short_id"] = picojson::value(json_data_incomming.get("device").get<string>().c_str());
						/*
						* TODO: dodělat saved
						*/
						json_object_outcomming["saved"] = picojson::value("true");
					}

				// argument má víc než 24 bytů == chyba
				} else {

					ByzanceLogger::debug("Invalid get argument\n");
					json_object_outcomming["status"] = picojson::value("error");
					json_object_outcomming["error"] = picojson::value("invalid argument");

				}

			}

		// pokud neexistuje label "device", vrátí se chyba
		} else {
			ByzanceLogger::error("*** ERROR mising label 'device'\n");
			json_object_outcomming["status"] = picojson::value("error");
			json_object_outcomming["error"] = picojson::value("missing device label");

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

			ByzanceLogger::log("matched topic command/system/restart\n");

			json_object_outcomming["status"] = picojson::value("ok");

			ByzanceLogger::debug("Restarting\n");

			wait_ms(200);
			HAL_NVIC_SystemReset();

		/*****************************************************
		 *     SYSTEM -> PING
		 *****************************************************/
		} else if (subtopic1.compare("ping") == 0) {

			ByzanceLogger::log("matched topic command/system/ping\n");

			ByzanceLogger::debug("Ping\n");

			json_object_outcomming["status"] = picojson::value("ok");
		}

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {

		// unknown subtopic
    	ByzanceLogger::error("*** ERROR: unknown subtopic\n");
    	json_object_outcomming["status"] = picojson::value("error");
    	json_object_outcomming["error"] = picojson::value("unknown subtopic");
	}

}

#endif
