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

	static uint32_t binary_crc_calculated;
	static uint32_t binary_crc_expected;
	static uint32_t binary_size_expected;
	static uint32_t binary_size_written;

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

		/*****************************************************
		 *     UPLOAD -> START
		 *****************************************************/
		if (subtopic1.compare("start") == 0) {

			// povinný label size
			if(!json_data_incomming.contains("size") || !json_data_incomming.contains("crc")){

				ByzanceLogger::error("commands: missing label size or crc\n");
				return ERROR_CODE_MISSING_LABEL;
			}

			uint32_t subsector_begin = 0;
			uint32_t subsector_counter = 0;

			ByzanceLogger::info("commands: upload/start (yoda_firmware)\n");

			binary_crc_expected = (uint32_t)round(json_data_incomming.get("crc").get<double>());
			binary_size_expected = (uint32_t)round(json_data_incomming.get("size").get<double>());
			ByzanceLogger::debug("commands: receiving %d bytes of binary with crc=%d\n", binary_size_expected, binary_crc_expected);

			binary_crc_calculated = 0;

			// promaže EXTMEM
			subsector_begin		= _extmem->calculate_subsector_index(EXTPART_BINARY);
			subsector_counter	= _extmem->calculate_subsector_index(EXTPART_BINARY+binary_size_expected) - _extmem->calculate_subsector_index(EXTPART_BINARY) + 1;
			ByzanceLogger::debug("commands: mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsector_counter, subsector_begin);
			_extmem->erase_subsectors(subsector_begin, subsector_counter);
			ByzanceLogger::debug("commands: smazano= %d\n", subsector_counter*_extmem->get_subsector_size());

		/*****************************************************
		 *     UPLOAD -> END
		 *****************************************************/
		} else if (subtopic1.compare("end") == 0) {

			ByzanceLogger::info("commands: upload/end\n");
			ByzanceLogger::debug("commands: binary CRC expected = %u, calculated = %u\n", binary_crc_expected, binary_crc_calculated);

			// zapise CRC
			_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BINARY_CRC, &binary_crc_calculated, EXTMEM_SIZEOF_BINARY_CRC);

			// zapise yoda_firmware size
			_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BINARY_SIZE, &binary_size_expected, EXTMEM_SIZEOF_BINARY_SIZE);

			return ERROR_CODE_OK;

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

			ByzanceLogger::info("commands: receiving part %d of binary, decoded part size %d\n", part_index, decoded_size);

			// zápis samotné binárky yoda firmware
			// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat, protože to se stalo v upload_start
			_extmem->write_data(EXTPART_BINARY, binary_size_written, (char*)decoded_buffer, decoded_size, false);
			binary_size_written += decoded_size;

			binary_crc_calculated += part_crc_calculated;

			ByzanceLogger::debug("commands: succesfully written %d bytes so far\n", binary_size_written);

		}

	/*****************************************************
	 *
	 *     TOPIC UPDATE
	 *
	 *****************************************************/
	} else if (subtopic0.compare("update") == 0) {

		Component_TypeDef component;
		char* updating_full_id;

		// povinný label "component" a "device"
		if(!json_data_incomming.contains("component") || !json_data_incomming.contains("device")){

			ByzanceLogger::error("commands: missing label component or device\n");

			return ERROR_CODE_MISSING_LABEL;
		}

		updating_full_id = (char*)json_data_incomming.get("component").get<string>().c_str();

		if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "firmware") == 0){
			component = COMPONENT_FIRMWARE;
			ByzanceLogger::info("commands: update of component = firmware, full_id = %s\n", updating_full_id);
		} else if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "bootloader") == 0){
			component = COMPONENT_BOOTLOADER;
			ByzanceLogger::info("commands: update of component  = bootloader, full_id = %s\n",  updating_full_id);
		} else if(strcmp((char*)json_data_incomming.get("component").get<string>().c_str(), "backup") == 0){
			component = COMPONENT_BACKUP;
			ByzanceLogger::info("commands: update of component  = backup, full_id = %s\n", updating_full_id);
		} else {
			ByzanceLogger::error("commands: update of UNKNOWN COMPONENT");
			return ERROR_CODE_COMMAND_UNKNOWN_COMPONENT;
		}

		switch(component)
		{
		case COMPONENT_FIRMWARE:

			if(strcmp(updating_full_id, ByzanceCore::_fullID)==0){

				ByzanceLogger::info("commands: yoda updatuje sebe sameho\n");

				// zapise flash_flag
				uint32_t flag = 1;
				_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_FLASHFLAG, (char*)&flag, EXTMEM_SIZEOF_FLASHFLAG);

			} else {

				ByzanceLogger::info("commands: yoda updatuje nejaky device\n");

				// todo: tu by  mohla byt kontrola devlistu, jestli takovy device existuje

			}

			return ERROR_CODE_OK;

			break;

		case COMPONENT_BOOTLOADER:

			if(strcmp(updating_full_id, ByzanceCore::_fullID)==0){

				ByzanceLogger::info("commands: yoda updatuje sebe sameho\n");

				// tady si yoda prekopiruje binarku z extmem do intmem

			} else {

				ByzanceLogger::info("commands: yoda updatuje nejaky device\n");

				// todo: tu by  mohla byt kontrola devlistu, jestli takovy device existuje

				// todo: tu yoda posle binarku do device

			}

			break;

		case COMPONENT_BACKUP:

			if(strcmp(updating_full_id, ByzanceCore::_fullID)==0){

				ByzanceLogger::info("commands: yoda updatuje svuj backup\n");

				// tady si yoda prekopiruje binarku z extmem univerzalniho sektoru do backupovaciho

			} else {

				// device nema moznost nahrat zalozni binarku, vratim chybu
				ByzanceLogger::error("commands: device backup update not supported\n");

				return ERROR_CODE_COMMAND_DEVICE_BACKUP_FAILED;
			}

			break;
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

			// Pridam device a rovnou zkontroluju vysledek operace.
			if(DevList::add_device(NULL, (char*)json_data_incomming.get("device").get<string>().c_str(), 1) != DEVLIST_OK){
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
				DevList::get_short_id(&short_id, (char*)json_data_incomming.get("device").get<string>().c_str());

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
					bool saved; 	DevList::is_saved(&saved, short_id);
					json_object_outcomming["saved"] = picojson::value(saved);

					ItfEnum_TypeDef itf; 	DevList::get_itf(&itf, short_id);
					json_object_outcomming["interface"] = picojson::value((double) itf);

					StateEnum_TypeDef state; 	DevList::get_state(&state, short_id);
					json_object_outcomming["state"] = picojson::value((double) state);

					// timeout cnt Tom nepotrebuje

					return ERROR_CODE_OK;
				}

			// argument má míň než 24 bytů == očekávám pravděpodobně short id
			} else if(json_data_incomming.get("device").get<string>().length()<24){

				char* full_id;
				int16_t short_id;
				short_id = atoi((char*)json_data_incomming.get("device").get<string>().c_str());

				ByzanceLogger::info("commands: expected short id = %d\n", short_id);

				DevList::get_full_id_at_index(&full_id, short_id);

				// chyba device
				if(full_id == NULL){

					ByzanceLogger::error("commands: unknown short id\n");
					return ERROR_CODE_COMMAND_UNKNOWN_SHORTID;

				// device OK
				} else {
					json_object_outcomming["full_id"] = picojson::value(full_id);
					json_object_outcomming["short_id"] = picojson::value((double)short_id);

					/*
					* TODO: dodělat
					*/
					bool saved; 	DevList::is_saved(&saved, short_id);
					json_object_outcomming["saved"] = picojson::value(saved);

					ItfEnum_TypeDef itf; 	DevList::get_itf(&itf, short_id);
					json_object_outcomming["interface"] = picojson::value((double) itf);

					StateEnum_TypeDef state; 	DevList::get_state(&state, short_id);
					json_object_outcomming["state"] = picojson::value((double) state);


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
