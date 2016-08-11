#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2Commands.h"

void YodaG2Commands::Parse(MQTT::MessageData& md){

	Component_TypeDef component = COMPONENT_UNKNOWN;

	// připraví odchozí json typu objekt
	picojson::object json_outcomming;
	json_outcomming["type"] = picojson::value("response");

	ByzanceLogger::debug("COMMAND CALLBACK\n");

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

	/*
	 * Convert topic name and message payload to the string
	 */
	string incomming_topic_name	((char*) md.topicName.lenstring.data, 	md.topicName.lenstring.len);
	string incomming_payload	((char*) md.message.payload, 			md.message.payloadlen);

    char outcomming_topic_name[MQTT_MAX_TOPIC_SIZE];

	/*****************************************************
	 *****************************************************
	 ******
	 ******     PARSE INCOMMING JSON
	 ******
	 *****************************************************
	 *****************************************************/
    picojson::value json_incomming;
    const char * s = incomming_payload.c_str();
    string err = picojson::parse(json_incomming, s, s + strlen(s));

	// there is no error while parsing JSON
	if(err.empty()){

		// zkontroluje, jesti je JSON object
		if (json_incomming.is<picojson::object>()) {

#if ENABLE_JSON_CONSOLE
			// přečte json object a vypíše do konzole
			ByzanceLogger::debug("************************************\n");
			ByzanceLogger::debug("* Incomming JSON:\n");
			const picojson::object& o = json_incomming.get<picojson::object>();
			for (picojson::object::const_iterator i = o.begin(); i != o.end(); ++i) {
				ByzanceLogger::debug("* %s - %s\n", i->first.c_str(), i->second.to_str().c_str());
			}
			ByzanceLogger::debug("************************************\n");
#endif

			if(json_incomming.contains("messageId")){
				goto logic;
			} else {
				// incomming json doesn't contain label messageId
				ByzanceLogger::error("*** ERROR: missing messageId\n");
				json_outcomming["status"] = picojson::value("error");
				json_outcomming["error"] = picojson::value("missing label messageId");
				
			}

		// incomming json isn't object
		} else {
			ByzanceLogger::error("*** ERROR incomming json isnt object\n");
			json_outcomming["status"] = picojson::value("error");
			json_outcomming["error"] = picojson::value("json is't object");
			
		}

	// incomming json isn't valid
	} else {
		ByzanceLogger::error("*** ERROR: invalid JSON\n");
		json_outcomming["status"] = picojson::value("error");
		json_outcomming["error"] = picojson::value("invalid JSON");
		
	}

	logic:

	// vložím od ochozího jsonu stejný messageId, jako je příchozí
	json_outcomming["messageId"] = picojson::value(json_incomming.get("messageId").get<string>().c_str());

	char subtopic2[MQTT_MAX_TOPIC_SIZE];
	char subtopic3[MQTT_MAX_TOPIC_SIZE];

	int i = 0;
	int res2 = 0;
	int res3 = 0;

	// načte druhý a třetí level topicu do proměnné
	res2 = get_subtopic(incomming_topic_name.c_str(), subtopic2, 2);
	res3 = get_subtopic(incomming_topic_name.c_str(), subtopic3, 3);

	/*****************************************************
	 *
	 *     TOPIC UPLOAD
	 *
	 *****************************************************/
	if (strcmp("upload", subtopic2) == 0) {

		// ve všech třech následujících funkcích je povinný label "component".
		if(json_incomming.contains("component")){

			/*
			 * rozparsuje komponentu
			 */
			if(strcmp((char*)json_incomming.get("component").get<string>().c_str(), "yoda_firmware") == 0){
				component = COMPONENT_YODA_FIRMWARE;

			} else if(strcmp((char*)json_incomming.get("component").get<string>().c_str(), "yoda_bootloader") == 0){
				component = COMPONENT_YODA_BOOTLOADER;

			} else if(strcmp((char*)json_incomming.get("component").get<string>().c_str(), "yoda_backup") == 0){
				component = COMPONENT_YODA_BACKUP;

			} else if(strcmp((char*)json_incomming.get("component").get<string>().c_str(), "device_firmware") == 0){
				component = COMPONENT_DEVICE_FIRMWARE;

			} else if(strcmp((char*)json_incomming.get("component").get<string>().c_str(), "device_bootloader") == 0){
				component = COMPONENT_DEVICE_BOOTLOADER;

			} else {
				component = COMPONENT_UNKNOWN;

				ByzanceLogger::debug("*** ERROR: unknown component\n");
				json_outcomming["status"] = picojson::value("error");
				json_outcomming["error"] = picojson::value("unknown component");

				
			}

			/*****************************************************
			 *     UPLOAD -> START
			 *****************************************************/
			if (strcmp("start", subtopic3) == 0) {

				// povinný label size
				if(json_incomming.contains("size")){

					uint32_t subsector_begin = 0;
					uint32_t subsector_counter = 0;

					switch(component)
					{
						case COMPONENT_YODA_FIRMWARE:

							ByzanceLogger::log("matched topic command/upload/start (yoda_firmware)\n");

							yoda_firmware_size = (uint32_t)round(json_incomming.get("size").get<double>());

							ByzanceLogger::debug("Receiving %d bytes of yoda_firmware\n", yoda_firmware_size);

							// crc je zatím nepovinný parametr
							if(json_incomming.contains("crc")){
								ByzanceLogger::debug("Expected yoda_firmware CRC %d\n",(uint32_t)round(json_incomming.get("crc").get<double>()));
								yoda_firmware_crc_expected = (uint32_t)round(json_incomming.get("crc").get<double>());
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

							json_outcomming["status"] = picojson::value("ok");

							break;

						case COMPONENT_YODA_BOOTLOADER:

							ByzanceLogger::log("matched topic command/upload/start (yoda_bootloader)\n");

							yoda_bootloader_size = (uint32_t)round(json_incomming.get("size").get<double>());

							ByzanceLogger::debug("Receiving %d bytes of yoda_bootloader\n", yoda_bootloader_size);

							// crc je zatím nepovinný parametr
							if(json_incomming.contains("crc")){
								ByzanceLogger::debug("Expected yoda_bootloader CRC %d\n",(uint32_t)round(json_incomming.get("crc").get<double>()));
								yoda_bootloader_crc_expected = (uint32_t)round(json_incomming.get("crc").get<double>());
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

							json_outcomming["status"] = picojson::value("ok");

							break;

						case COMPONENT_YODA_BACKUP:

							ByzanceLogger::log("matched topic command/upload/start (yoda_backup)\n");

							yoda_backup_size = (uint32_t)round(json_incomming.get("size").get<double>());

							ByzanceLogger::debug("Receiving %d bytes of yoda_backup\n", yoda_backup_size);

							// crc je zatím nepovinný parametr
							if(json_incomming.contains("crc")){
								ByzanceLogger::debug("Expected yoda_backup CRC %d\n",(uint32_t)round(json_incomming.get("crc").get<double>()));
								yoda_backup_crc_expected = (uint32_t)round(json_incomming.get("crc").get<double>());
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

							json_outcomming["status"] = picojson::value("ok");

							break;

						case COMPONENT_DEVICE_FIRMWARE:

							ByzanceLogger::log("matched topic command/upload/start (device_firmware)\n");

							device_firmware_size = (uint32_t)round(json_incomming.get("size").get<double>());

							ByzanceLogger::debug("Receiving %d bytes of device_firmware\n", device_firmware_size);

							// crc je zatím nepovinný parametr
							if(json_incomming.contains("crc")){
								ByzanceLogger::debug("Expected device_firmware CRC %d\n",(uint32_t)round(json_incomming.get("crc").get<double>()));
								device_firmware_crc_expected = (uint32_t)round(json_incomming.get("crc").get<double>());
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

							json_outcomming["status"] = picojson::value("ok");

							break;

						case COMPONENT_DEVICE_BOOTLOADER:

							ByzanceLogger::log("matched topic command/upload/start (device_bootloader)\n");

							device_bootloader_size = (uint32_t)round(json_incomming.get("size").get<double>());

							ByzanceLogger::debug("Receiving %d bytes of device_bootloader\n", device_bootloader_size);

							// crc je zatím nepovinný parametr
							if(json_incomming.contains("crc")){
								ByzanceLogger::debug("Expected device_bootloader CRC %d\n",(uint32_t)round(json_incomming.get("crc").get<double>()));
								device_bootloader_crc_expected = (uint32_t)round(json_incomming.get("crc").get<double>());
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

							json_outcomming["status"] = picojson::value("ok");

							break;

						default:
							ByzanceLogger::debug("*** ERROR: unknown component\n");
							json_outcomming["status"] = picojson::value("error");
							json_outcomming["error"] = picojson::value("unknown component");
							
					}

				// chybí label size
				} else {
					ByzanceLogger::debug("*** ERROR: missing label 'size'\n");
					json_outcomming["status"] = picojson::value("error");
					json_outcomming["error"] = picojson::value("missing label 'size'");
					
				}


			/*****************************************************
			 *     UPLOAD -> END
			 *****************************************************/
			} else if (strcmp("end", subtopic3) == 0) {

				switch(component)
				{
					case COMPONENT_YODA_FIRMWARE:

						ByzanceLogger::log("matched topic command/upload/end (yoda_firmware)\n");
						ByzanceLogger::log("yoda_firmware CRC expected = 0x%08X, calculated = 0x%08X\n", yoda_firmware_crc_expected, yoda_firmware_crc_calculated);

						// zapise CRC
						Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_FIRMWARE_CRC, (char*)&yoda_firmware_crc_calculated, EXTMEM_SIZEOF_YODA_FIRMWARE_CRC);

						// zapise yoda_firmware size
						Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_FIRMWARE_SIZE, (char*)&yoda_firmware_size, EXTMEM_SIZEOF_YODA_FIRMWARE_SIZE);

						json_outcomming["status"] = picojson::value("ok");

						break;

					case COMPONENT_YODA_BOOTLOADER:

						ByzanceLogger::log("matched topic command/upload/end (yoda_bootloader)\n");
						ByzanceLogger::log("yoda_bootloader CRC expected = 0x%08X, calculated = 0x%08X\n", yoda_bootloader_crc_expected, yoda_bootloader_crc_calculated);

						// zapise CRC
						Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BOOTLOADER_CRC, (char*)&yoda_bootloader_crc_calculated, EXTMEM_SIZEOF_YODA_BOOTLOADER_CRC);

						// zapise yoda_bootloader size
						Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BOOTLOADER_SIZE, (char*)&yoda_bootloader_size, EXTMEM_SIZEOF_YODA_BOOTLOADER_SIZE);

						json_outcomming["status"] = picojson::value("ok");

						break;

					case COMPONENT_YODA_BACKUP:

						ByzanceLogger::log("matched topic command/upload/end (yoda_backup)\n");
						ByzanceLogger::log("yoda_backup CRC expected = 0x%08X, calculated = 0x%08X\n", yoda_backup_crc_expected, yoda_backup_crc_calculated);

						// zapise CRC
						Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BACKUP_CRC, (char*)&yoda_backup_crc_calculated, EXTMEM_SIZEOF_YODA_BACKUP_CRC);

						// zapise yoda_backup size
						Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BACKUP_SIZE, (char*)&yoda_backup_size, EXTMEM_SIZEOF_YODA_BACKUP_SIZE);

						json_outcomming["status"] = picojson::value("ok");

						break;

					case COMPONENT_DEVICE_FIRMWARE:

						ByzanceLogger::log("matched topic command/upload/end (device_firmware)\n");
						ByzanceLogger::log("device_firmware CRC expected = 0x%08X, calculated = 0x%08X\n", device_firmware_crc_expected, device_firmware_crc_calculated);

						json_outcomming["status"] = picojson::value("ok");

						break;

					case COMPONENT_DEVICE_BOOTLOADER:

						ByzanceLogger::log("matched topic command/upload/end (device_bootloader)\n");
						ByzanceLogger::log("device_bootloader CRC expected = 0x%08X, calculated = 0x%08X\n", device_bootloader_crc_expected, device_bootloader_crc_calculated);

						json_outcomming["status"] = picojson::value("ok");

						break;

					default:

						ByzanceLogger::error("*** ERROR: unknown component\n");
						json_outcomming["status"] = picojson::value("error");
						json_outcomming["error"] = picojson::value("unknown component");
						
				}

			/*****************************************************
			 *     UPLOAD -> DATA
			 *****************************************************/
			} else if (strcmp("data", subtopic3) == 0) {

				ByzanceLogger::log("matched topic command/upload/data\n");

				// povinný label part
				if(json_incomming.contains("part") && json_incomming.contains("size") && json_incomming.contains("data")){
					json_outcomming["status"] = picojson::value("ok");

					uint32_t part_index = 0;
					uint32_t part_size = 0;
					uint32_t part_crc_received = 0;
					uint32_t part_crc_calculated = 0;

					part_index	= (uint32_t)round(json_incomming.get("part").get<double>());
					part_size	= (uint32_t)round(json_incomming.get("size").get<double>());

					ByzanceLogger::log("part_index = %d, part_size = %d\n", part_index, part_size);

					// prepocita CRC konkretniho packetu
					for(i=0; i<part_size; i++){
						part_crc_calculated+=((char*)json_incomming.get("data").get<string>().c_str())[i];;
					}

					ByzanceLogger::log("Calculated CRC of this packet = %08X\n", part_crc_calculated);

					if(json_incomming.contains("crc")){
						part_crc_received = (uint32_t)round(json_incomming.get("crc").get<double>());
						ByzanceLogger::log("Received CRC of this packet = %08X\n", part_crc_received);
					}

					unsigned char decoded_buffer[1024];
					size_t decoded_size;

					if(mbedtls_base64_decode(decoded_buffer, sizeof(decoded_buffer), &decoded_size, (unsigned char*)json_incomming.get("data").get<string>().c_str(), part_size) == 0){

						ByzanceLogger::debug("**** DECODE OK, decoded_size = %d ***\n", decoded_size);

					} else {

						ByzanceLogger::debug("**** DECODE ERROR ***\n");
						
					}

					switch(component)
					{
						case COMPONENT_YODA_FIRMWARE:

							ByzanceLogger::log("Receiving part %d of yoda_firmware with size %d\n", part_index, decoded_size);

							// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat, protože to se stalo v upload_start
							Byzance::_extmem->write_data(EXTPART_YODA_FIRMWARE, yoda_firmware_written, (char*)decoded_buffer, decoded_size, false);
							yoda_firmware_written += decoded_size;

							if(json_incomming.contains("crc")){
								yoda_firmware_crc_calculated += part_crc_received;
							}

							ByzanceLogger::log("Succesfully written %d bytes\n", yoda_firmware_written);

							json_outcomming["status"] = picojson::value("ok");

							break;

						case COMPONENT_YODA_BOOTLOADER:

							ByzanceLogger::log("Receiving part %d of yoda_bootloader with size %d\n", part_index, decoded_size);

							// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat, protože to se stalo v upload_start
							Byzance::_extmem->write_data(EXTPART_BOOTLOADER, yoda_bootloader_written, (char*)decoded_buffer, decoded_size, false);
							yoda_bootloader_written += decoded_size;

							if(json_incomming.contains("crc")){
								yoda_bootloader_crc_calculated += part_crc_received;
							}

							ByzanceLogger::log("Succesfully written %d bytes\n", yoda_bootloader_written);

							json_outcomming["status"] = picojson::value("ok");

							break;

						case COMPONENT_YODA_BACKUP:

							ByzanceLogger::log("Receiving part %d of yoda_backup with size %d\n", part_index, decoded_size);

							// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat, protože to se stalo v upload_start
							Byzance::_extmem->write_data(EXTPART_BACKUP_FIRMWARE, yoda_backup_written, (char*)decoded_buffer, decoded_size, false);
							yoda_backup_written += decoded_size;

							if(json_incomming.contains("crc")){
								yoda_backup_crc_calculated += part_crc_received;
							}

							ByzanceLogger::log("Succesfully written %d bytes\n", yoda_backup_written);

							json_outcomming["status"] = picojson::value("ok");

							break;

						case COMPONENT_DEVICE_FIRMWARE:

							ByzanceLogger::log("Receiving part %d of device_firmware with size %d\n", part_index, decoded_size);

							// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat, protože to se stalo v upload_start
							Byzance::_extmem->write_data(EXTPART_DEVICE_FIRMWARE, device_firmware_written, (char*)decoded_buffer, decoded_size, false);
							device_firmware_written += decoded_size;

							if(json_incomming.contains("crc")){
								device_firmware_crc_calculated += part_crc_received;
							}

							ByzanceLogger::log("Succesfully written %d bytes\n", device_firmware_written);

							json_outcomming["status"] = picojson::value("ok");

							break;

						case COMPONENT_DEVICE_BOOTLOADER:

							ByzanceLogger::log("Receiving part %d of device_bootloader with size %d\n", part_index, decoded_size);

							// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat, protože to se stalo v upload_start
							Byzance::_extmem->write_data(EXTPART_BOOTLOADER, device_bootloader_written, (char*)decoded_buffer, decoded_size, false);
							device_bootloader_written += decoded_size;

							if(json_incomming.contains("crc")){
								device_bootloader_crc_calculated += part_crc_received;
							}

							ByzanceLogger::log("Succesfully written %d bytes\n", device_bootloader_written);

							json_outcomming["status"] = picojson::value("ok");

							break;

						default:

							ByzanceLogger::error("*** ERROR: unknown component\n");
							json_outcomming["status"] = picojson::value("error");
							json_outcomming["error"] = picojson::value("unknown component");
							
					}

				// chybí nektery z labelu "part, data, size"
				} else {
					ByzanceLogger::error("*** ERROR: some of labels are missing\n");
					json_outcomming["status"] = picojson::value("error");
					json_outcomming["error"] = picojson::value("some of labels are missing");
					
				}

			}

		// missing label 'component'
		} else {
	    	ByzanceLogger::debug("*** ERROR: missing label 'component'\n");
	    	json_outcomming["status"] = picojson::value("error");
	    	json_outcomming["error"] = picojson::value("missing label 'component'");
	    	
		}

	/*****************************************************
	 *
	 *     TOPIC UPDATE
	 *
	 *****************************************************/
	} else if (strcmp("update", subtopic2) == 0) {

		// povinný label "component"
		if(json_incomming.contains("component")){

			/*****************************************************
			 *     UPDATE -> YODA_FIRMWARE
			 *****************************************************/
			if(strcmp((char*)json_incomming.get("component").get<string>().c_str(), "yoda_firmware") == 0){
				ByzanceLogger::log("matched topic command/update (yoda_firmware)\n");

				// zapise flash_flag
				uint32_t flag = 1;
				Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_FLASHFLAG, (char*)&flag, EXTMEM_SIZEOF_FLASHFLAG);

			/*****************************************************
			 *     UPDATE -> YODA_BOOTLOADER
			*****************************************************/
			} else if(strcmp((char*)json_incomming.get("component").get<string>().c_str(), "yoda_bootloader") == 0){
				ByzanceLogger::log("matched topic command/update (yoda_bootloader)\n");

			/*****************************************************
			 *     UPDATE -> YODA_BACKUP
			 *****************************************************/
			} else if(strcmp((char*)json_incomming.get("component").get<string>().c_str(), "yoda_backup") == 0){
				ByzanceLogger::log("matched topic command/update (yoda_backup)\n");

			/*****************************************************
			 *     UPDATE -> DEVICE_BOOTLOADER
			*****************************************************/
			} else if(strcmp((char*)json_incomming.get("component").get<string>().c_str(), "device_bootloader") == 0){
				ByzanceLogger::log("matched topic command/update (device_bootloader)\n");

				// povinný label device
				if(json_incomming.contains("device")){
					json_outcomming["status"] = picojson::value("ok");

				// missing label 'device'
				} else {
					ByzanceLogger::error("*** ERROR: missing label 'device'\n");
					json_outcomming["status"] = picojson::value("error");
					json_outcomming["error"] = picojson::value("missing label 'device'");
				}

			/*****************************************************
			 *     UPDATE -> DEVICE_FIRMWARE
			*****************************************************/
			} else if(strcmp((char*)json_incomming.get("component").get<string>().c_str(), "device_firmware") == 0){
				ByzanceLogger::log("matched topic command/update (device_firmware)\n");

				// povinný label device
				if(json_incomming.contains("device")){
					json_outcomming["status"] = picojson::value("ok");

				// missing label 'device'
				} else {
					ByzanceLogger::error("*** ERROR: missing label 'device'\n");
					json_outcomming["status"] = picojson::value("error");
					json_outcomming["error"] = picojson::value("missing label 'device'");
				}

			/*****************************************************
			 *     ***** UPDATE -> COMPONENT ERROR *****
			*****************************************************/
			} else {
				ByzanceLogger::error("*** ERROR: unknown component\n");
				json_outcomming["status"] = picojson::value("error");
				json_outcomming["error"] = picojson::value("unknown component");
			}

			json_outcomming["status"] = picojson::value("ok");

		// chybí jeden z povinných labelů
		} else {
	    	ByzanceLogger::debug("*** ERROR: missing label 'component'\n");
	    	json_outcomming["status"] = picojson::value("error");
	    	json_outcomming["error"] = picojson::value("missing labels");
		}

	/*****************************************************
	 *
	 *     TOPIC DEVICE
	 *
	 *****************************************************/
	} else if (strcmp("device", subtopic2) == 0) {

		// ve všech třech následujících funkcích je povinný label "device".
		if(json_incomming.contains("device")){

			/*****************************************************
			 *     DEVICE -> ADD
			 *****************************************************/
			if (strcmp("add", subtopic3) == 0) {

				ByzanceLogger::log("matched topic command/device/add\n");

				int16_t short_id = 0;
				short_id = Byzance::_dev_list->add_device((char*)json_incomming.get("device").get<string>().c_str(), 1);

				// error
				if(short_id<0){
					ByzanceLogger::debug("Adding device %s failed\n", (char*)json_incomming.get("device").get<string>().c_str());
					json_outcomming["status"] = picojson::value("error");
					json_outcomming["error"] = picojson::value("add failed");

				// adding successful
				} else {
					ByzanceLogger::debug("Adding device %s sucessed, short id = %d\n", (char*)json_incomming.get("device").get<string>().c_str(), short_id);

					// todo: sem ještě přidat kontrolu, jestli zařízení už existuje, nebo neexistovalo a přidává se jako nové
					json_outcomming["status"] = picojson::value("ok");
					json_outcomming["result"] = picojson::value("new");
				}

			/*****************************************************
			 *     DEVICE -> REMOVE
			 *****************************************************/
			} else if (strcmp("remove", subtopic3) == 0) {

				ByzanceLogger::log("matched topic command/device/remove\n");

				int16_t res = 0;
				res = Byzance::_dev_list->remove_device((char*)json_incomming.get("device").get<string>().c_str());

				// error
				if(res<=0){
					ByzanceLogger::debug("Removing device %s failed\n", json_incomming.get("device").get<string>().c_str());
					json_outcomming["status"] = picojson::value("error");
					json_outcomming["error"] = picojson::value("remove failed");

				} else {
					ByzanceLogger::debug("Removing device %s sucessed\n", json_incomming.get("device").get<string>().c_str());
					json_outcomming["status"] = picojson::value("ok");
					json_outcomming["result"] = picojson::value("removed");

				}

			/*****************************************************
			 *     DEVICE -> GET
			 *****************************************************/
			} else if (strcmp("get", subtopic3) == 0) {

				ByzanceLogger::log("matched topic command/device/get\n");

				// argument má 24 bytů == očekávám pravděpodobně full id
				if(json_incomming.get("device").get<string>().length()==24){

					int16_t short_id = 0;
					short_id = Byzance::_dev_list->get_short_id((char*)json_incomming.get("device").get<string>().c_str());
					char buffer[128];

					// chyba pri zjistovani
					if(short_id<0){
						ByzanceLogger::debug("unknown GET full id\n");
						json_outcomming["status"] = picojson::value("error");
						json_outcomming["error"] = picojson::value("unknown full id");

					} else {

						json_outcomming["status"] = picojson::value("ok");
						json_outcomming["full_id"] = picojson::value((char*)json_incomming.get("device").get<string>().c_str());
						sprintf(buffer, "%d", short_id);
						json_outcomming["short_id"] = picojson::value(buffer);
						/*
						 * TODO: dodělat saved
						 */
						json_outcomming["saved"] = picojson::value("true");
					}

				// argument má míň než 24 bytů == očekávám pravděpodobně short id
				} else if(json_incomming.get("device").get<string>().length()<24){

					char* full_id;
					int16_t index;
					index = atoi((char*)json_incomming.get("device").get<string>().c_str());

					full_id = Byzance::_dev_list->get_full_id_at_index(index);

					// chyba device
					if(full_id==NULL){
						ByzanceLogger::debug("unknown GET short id\n");
						json_outcomming["status"] = picojson::value("error");
						json_outcomming["error"] = picojson::value("unknown short id");
					// device OK
					} else {
						json_outcomming["status"] = picojson::value("ok");
						json_outcomming["full_id"] = picojson::value(full_id);
						json_outcomming["short_id"] = picojson::value(json_incomming.get("device").get<string>().c_str());
						/*
						* TODO: dodělat saved
						*/
						json_outcomming["saved"] = picojson::value("true");
					}

				// argument má víc než 24 bytů == chyba
				} else {

					ByzanceLogger::debug("Invalid get argument\n");
					json_outcomming["status"] = picojson::value("error");
					json_outcomming["error"] = picojson::value("invalid argument");

				}

			}

		// pokud neexistuje label "device", vrátí se chyba
		} else {
			ByzanceLogger::error("*** ERROR mising label 'device'\n");
			json_outcomming["status"] = picojson::value("error");
			json_outcomming["error"] = picojson::value("missing device label");

		}

	/*****************************************************
	 *
	 *     TOPIC SYSTEM
	 *
	 *****************************************************/
	} else if (strcmp("system", subtopic2) == 0) {

		/*****************************************************
		 *     SYSTEM -> RESTART
		 *****************************************************/
		if (strcmp("restart", subtopic3) == 0){

			ByzanceLogger::log("matched topic command/system/restart\n");

			json_outcomming["status"] = picojson::value("ok");

			ByzanceLogger::debug("Restarting\n");

			/*
			 * serializuje odpověď a odešle už teď
			 */
			string str = picojson::value(json_outcomming).serialize();
			ByzanceLogger::debug("serialized response = %s\r\n" , str.c_str());

			// topic má jenom subtopic level 2, ale nikoliv level 3
			sprintf(outcomming_topic_name, "yoda_%s/command_out/system/restart", Byzance::_fullID);
			Byzance::_client->publish(outcomming_topic_name, (char*)str.c_str(), str.length(), MQTT::QOS1);

			wait_ms(200);
			HAL_NVIC_SystemReset();

		/*****************************************************
		 *     SYSTEM -> PING
		 *****************************************************/
		} else if (strcmp("ping", subtopic3) == 0){

			ByzanceLogger::log("matched topic command/system/ping\n");

			ByzanceLogger::debug("Ping\n");

			json_outcomming["status"] = picojson::value("ok");
		}

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {

		// unknown subtopic
    	ByzanceLogger::error("*** ERROR: unknown subtopic\n");
    	json_outcomming["status"] = picojson::value("error");
    	json_outcomming["error"] = picojson::value("unknown subtopic");
	}

	/*****************************************************
	 *****************************************************
	 ******
	 ******     SERIALIZE OUTCOMMING RESPONSE
	 ******
	 *****************************************************
	 *****************************************************/

	string str = picojson::value(json_outcomming).serialize();
	//ByzanceLogger::debug("serialized response = %s\r\n" , str.c_str());

#if ENABLE_JSON_CONSOLE
	ByzanceLogger::debug("************************************\n");
	ByzanceLogger::debug("* Outcomming JSON:\n");
	for (picojson::object::const_iterator i = json_outcomming.begin(); i != json_outcomming.end(); ++i) {
		ByzanceLogger::debug("* %s - %s\n", i->first.c_str(), i->second.to_str().c_str());
	}
	ByzanceLogger::debug("************************************\n");
#endif


	// topic má jenom subtopic level 2, ale nikoliv level 3
	if((res2==0) && (res3)){
		sprintf(outcomming_topic_name, "yoda_%s/command_out/%s", Byzance::_fullID, subtopic2);

	// topic má subtopic level 2 i subtopic level 3
	} else if((res2==0) && (res3==0)){
		sprintf(outcomming_topic_name, "yoda_%s/command_out/%s/%s", Byzance::_fullID, subtopic2, subtopic3);
	}

	Byzance::_client->publish(outcomming_topic_name, (char*)str.c_str(), str.length(), MQTT::QOS1);

}

#endif
