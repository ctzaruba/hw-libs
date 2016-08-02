#if defined(TARGET_BYZANCE_YODAG2)

#include "CommandsYodaG2.h"
#include "extmem_config.h"
#include "Byzance_YODAG2.h"

void CommandsYodaG2::Parse(MQTT::MessageData& md){

	/*
	 * Následujících 5 skupin proměnných by mohly být spojené do jedné skupiny
	 *
	 * Tento přístup ale přináší možnost toho, že packety s firmwarem
	 * můžou chodit různě namíchané pro různé zařízení a aplikace proti tomu bude odolná
	 * a packety správně interpretuje
	 */

	static uint32_t yoda_firmware_crc_calculated;
	static uint32_t yoda_firmware_crc_counter;
	static uint32_t yoda_firmware_size;

	static uint32_t yoda_backup_crc_calculated;
	static uint32_t yoda_backup_crc_counter;
	static uint32_t yoda_backup_size;

	static uint32_t yoda_bootloader_crc_calculated;
	static uint32_t yoda_bootloader_crc_counter;
	static uint32_t yoda_bootloader_size;

	static uint32_t device_firmware_crc_calculated;
	static uint32_t device_firmware_crc_counter;
	static uint32_t device_firmware_size;

	static uint32_t device_bootloader_crc_calculated;
	static uint32_t device_bootloader_crc_counter;
	static uint32_t device_bootloader_size;

	MQTT::Message &message = md.message;
	string topicName((char*) md.topicName.lenstring.data, md.topicName.lenstring.len);
	//ByzanceLogger::debug("Incoming topic:%s\n", topicName.c_str());

	char response_topic_name[MQTT_MAX_TOPIC_SIZE];
	char response_payload[MQTT_MAX_PAYLOAD_SIZE];
	sprintf(response_payload, "ok"); // payload odpovědi je zatím defaultně OK

	char subtopic2[MQTT_MAX_TOPIC_SIZE];
	char subtopic3[MQTT_MAX_TOPIC_SIZE];

	int i = 0;
	int res = 0;

	uint32_t flag = 0;

	// načte druhý a třetí level topicu do proměnné
	res = get_subtopic(topicName, subtopic2, 2);
	res = get_subtopic(topicName, subtopic3, 3);

	//ByzanceLogger::debug("sub2 = %s\n", subtopic2);
	//ByzanceLogger::debug("sub3 = %s\n", subtopic3);

	//string command = topicName.substr(topicName.rfind("/") + 1);

	//ByzanceLogger::debug("command=%s ", command.c_str());
	//ByzanceLogger::debug("data=%.*s\n", message.payloadlen, (char*)message.payload);

	if (strcmp("state", subtopic2) == 0) {

		Byzance::mqtt_send_state();

	} else if (strcmp("restart", subtopic2) == 0){

		ByzanceLogger::debug("Restarting\n");
		wait_ms(200);
		HAL_NVIC_SystemReset();

	} else if (strcmp("device", subtopic2) == 0){

		string received_payload((char*) message.payload, message.payloadlen);

		// prida novy device
		if (strcmp("set", subtopic3) == 0){

			// todo: vyřešit varianty,
			//- kdy se zařízení přidá v pořádku (nikdy v listu nebylo)
			//- když už zařízení s tímto ID existuje
			//- kdy nastala chyba (list je plny etc.)

			ByzanceLogger::debug("Adding new device %s\n", received_payload.c_str());

			int16_t short_id = 0;
			short_id = Byzance::_dev_list->add_device((char*)received_payload.c_str(), 1);
			// error
			if(short_id<0){
				sprintf(response_payload, "error");
				ByzanceLogger::debug("Adding of device %s failed\n", received_payload.c_str());
			} else {
				sprintf(response_payload, "ok");
				ByzanceLogger::debug("Adding of device %s sucessed, short id = %d\n", received_payload.c_str(), short_id);
			}

			// potvrdí pridani
			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device/%s", Byzance::_fullID, subtopic3);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		// odebere device
		} if (strcmp("remove", subtopic3) == 0){

			// todo: vyřešit varianty,
			//- kdy se zařízení odebere v pořádku (bylo v listu a odebralo se)
			//- když zařízení nebylo odebráno (nikdy v listu nebylo)
			//- kdy nastala chyba (list je prazdny etc.)

			//string received_full_id((char*) message.payload, message.payloadlen);
			ByzanceLogger::debug("Removing device %s\n", received_payload.c_str());

			int16_t res = 0;
			res = Byzance::_dev_list->remove_device((char*)received_payload.c_str());
			// error
			if(res<=0){
				sprintf(response_payload, "error");
				ByzanceLogger::debug("Removing device %s failed\n", received_payload.c_str());
			} else {
				sprintf(response_payload, "ok");
				ByzanceLogger::debug("Removing device %s sucessed\n", received_payload.c_str());
			}

			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device/%s", Byzance::_fullID, subtopic3);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		// zjisti aktualni stav
		} if (strcmp("check", subtopic3) == 0){

			// todo: vyřešit varianty,
			//- kdyz zarizeni neni v listu a zeptam se na jeho stav

			ByzanceLogger::debug("Checking device %s\n", received_payload.c_str());

			int16_t res = 0;
			res = Byzance::_dev_list->get_short_id((char*)received_payload.c_str());
			// error
			if(res<=0){
				sprintf(response_payload, "error");
				ByzanceLogger::debug("Device %s doesn't exist in yoda\n", received_payload.c_str());
			} else {
				sprintf(response_payload, "ok");
				ByzanceLogger::debug("Device %s does exist in yoda\n", received_payload.c_str());
			}

			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device/%s", Byzance::_fullID, subtopic3);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		// zjisti adresu zarizeni na konkretni pozici
		} if (strcmp("get", subtopic3) == 0){

			// todo: poresit, kdyz pozadam o pozici vyssi, nez je pozic v devlistu

			uint32_t pos = 0;
			pos = atoi(received_payload.c_str());
			ByzanceLogger::debug("Getting device at position %d\n", pos);

			char *full_id;

			full_id = Byzance::_dev_list->get_full_id_at_index(pos);
			// error
			if(full_id==NULL){
				sprintf(response_payload, "error");
				ByzanceLogger::debug("Device %s doesn't exist in yoda\n", received_payload.c_str());
			} else {
				sprintf(response_payload, full_id);
				ByzanceLogger::debug("Device[%d] = %s\n", pos, full_id);
			}

			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device/%s", Byzance::_fullID, subtopic3);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		// zjisti pocet zarizeni, se kteryma se ma bavit
		} if (strcmp("get_devcounter", subtopic3) == 0){

			ByzanceLogger::debug("Getting devcounter\n");

			uint32_t len = 0;
			len = Byzance::_dev_list->list_length();
			sprintf(response_payload, "%d", len);
			ByzanceLogger::debug("len = %d\n", len);

			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device/%s", Byzance::_fullID, subtopic3);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		}

	} else if(strcmp("upload_start", subtopic3) == 0){

		uint32_t subsector_begin = 0;
		uint32_t subsector_counter = 0;

		if(strcmp("yoda_firmware", subtopic2) == 0){

			string yoda_firmware_size_string((char*) message.payload, message.payloadlen);
			yoda_firmware_size = atoi(yoda_firmware_size_string.c_str());
			ByzanceLogger::debug("Receiving %d bytes of yoda_firmware\n", yoda_firmware_size);

			yoda_firmware_crc_counter		= 0;
			yoda_firmware_crc_calculated	= 0;

			// TODO: podle velikosti prijate binarky overi, jestli je v ext pameti a v MCU dost mista
			// pokud ne, vyhodi zrovna chybu a prerusi proces update

			// zapíše flashFlag = 0;
			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_FLASHFLAG, (char*)&flag, EXTMEM_SIZEOF_FLASHFLAG);

			// zapíše size
			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_FIRMWARE_SIZE, (char*)&yoda_firmware_size, EXTMEM_SIZEOF_YODA_FIRMWARE_SIZE);

			// promaže paměť
			subsector_begin		= Byzance::_extmem->calculate_subsector_index(EXTPART_YODA_FIRMWARE);
			subsector_counter	= Byzance::_extmem->calculate_subsector_index(EXTPART_YODA_FIRMWARE+yoda_firmware_size) - Byzance::_extmem->calculate_subsector_index(EXTPART_YODA_FIRMWARE) + 1;
			ByzanceLogger::debug("mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsector_counter, subsector_begin);
			Byzance::_extmem->erase_subsectors(subsector_begin, subsector_counter);
			ByzanceLogger::debug("smazano= %d\n", yoda_firmware_size);

			// potvrdí start update
			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/yoda_firmware/upload_start", Byzance::_fullID);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("device_firmware", subtopic2) == 0){

			string device_firmware_size_string((char*) message.payload, message.payloadlen);
			device_firmware_size = atoi(device_firmware_size_string.c_str());
			ByzanceLogger::debug("Receiving %d bytes of device_firmware\n", device_firmware_size);

			// TODO: podle velikosti prijate binarky overi, jestli je v externi pameti a v MCU dost mista
			// pokud ne, vyhodi zrovna chybu a prerusi proces update

			// nezapisuju flash flag

			// zapíše size
			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVICE_FIRMWARE_SIZE, (char*)&device_firmware_size, EXTMEM_SIZEOF_DEVICE_FIRMWARE_SIZE);

			// promaže paměť
			subsector_begin		= Byzance::_extmem->calculate_subsector_index(EXTPART_DEVICE_FIRMWARE);
			subsector_counter	= Byzance::_extmem->calculate_subsector_index(EXTPART_DEVICE_FIRMWARE+device_firmware_size) - Byzance::_extmem->calculate_subsector_index(EXTPART_DEVICE_FIRMWARE) + 1;
			ByzanceLogger::debug("mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsector_counter, subsector_begin);
			Byzance::_extmem->erase_subsectors(subsector_begin, subsector_counter);
			ByzanceLogger::debug("smazano= %d\n", device_firmware_size);

			// potvrdí start update
			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device_firmware/upload_start", Byzance::_fullID);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("yoda_backup", subtopic2) == 0){

			string yoda_backup_size_string((char*) message.payload, message.payloadlen);
			yoda_backup_size = atoi(yoda_backup_size_string.c_str());
			ByzanceLogger::debug("Receiving %d bytes of yoda_backup\n", yoda_backup_size);

			// TODO: podle velikosti prijate binarky overi, jestli je v externi pameti a v MCU dost mista
			// pokud ne, vyhodi zrovna chybu a prerusi proces update

			// nezapisuju flash flag

			// zapíše size
			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BACKUP_SIZE, (char*)&yoda_backup_size, EXTMEM_SIZEOF_YODA_BACKUP_SIZE);

			// promaže paměť
			subsector_begin		= Byzance::_extmem->calculate_subsector_index(EXTPART_BACKUP_FIRMWARE);
			subsector_counter	= Byzance::_extmem->calculate_subsector_index(EXTPART_BACKUP_FIRMWARE+yoda_backup_size) - Byzance::_extmem->calculate_subsector_index(EXTPART_BACKUP_FIRMWARE) + 1;
			ByzanceLogger::debug("mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsector_counter, subsector_begin);
			Byzance::_extmem->erase_subsectors(subsector_begin, subsector_counter);
			ByzanceLogger::debug("smazano= %d\n", yoda_backup_size);

			// potvrdí start update
			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/yoda_backup/upload_start", Byzance::_fullID);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("yoda_bootloader", subtopic2) == 0){

			string yoda_bootloader_size_string((char*) message.payload, message.payloadlen);
			yoda_bootloader_size = atoi(yoda_bootloader_size_string.c_str());
			ByzanceLogger::debug("Receiving %d bytes of yoda_bootloader\n", yoda_backup_size);

			// TODO: podle velikosti prijate binarky overi, jestli je v externi pameti a v MCU dost mista
			// pokud ne, vyhodi zrovna chybu a prerusi proces update

			// promaže externí paměť
			subsector_begin		= Byzance::_extmem->calculate_subsector_index(EXTPART_BOOTLOADER);
			subsector_counter	= Byzance::_extmem->calculate_subsector_index(EXTPART_BOOTLOADER+yoda_bootloader_size) - Byzance::_extmem->calculate_subsector_index(EXTPART_BOOTLOADER) + 1;
			ByzanceLogger::debug("mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsector_counter, subsector_begin);
			Byzance::_extmem->erase_subsectors(subsector_begin, subsector_counter);
			ByzanceLogger::debug("smazano= %d\n", yoda_bootloader_size);

			// potvrdí start update
			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/yoda_bootloader/upload_start", Byzance::_fullID);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		}  else if (strcmp("device_bootloader", subtopic2) == 0){

			string device_bootloader_size_string((char*) message.payload, message.payloadlen);
			device_bootloader_size = atoi(device_bootloader_size_string.c_str());
			ByzanceLogger::debug("Receiving %d bytes of device_bootloader\n", device_bootloader_size);

			// TODO: podle velikosti prijate binarky overi, jestli je v externi pameti a v MCU dost mista
			// pokud ne, vyhodi zrovna chybu a prerusi proces update

			// potvrdí start update
			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device_bootloader/upload_start", Byzance::_fullID);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		}

	} else if (strcmp("upload_end", subtopic3) == 0) {

		if (strcmp("yoda_firmware", subtopic2) == 0){

			ByzanceLogger::debug("yoda_firmware END\n");

			ByzanceLogger::debug("Calculated yoda_firmware CRC is 0x%08X\n", yoda_firmware_crc_calculated);
			yoda_firmware_crc_counter = 0;
			yoda_firmware_size = 0;

			// TODO: tady by se měla vypočítaná hodnota CRC porovnat s přijatou
			// pokud se nebude shodovat, vyhodí chybu Homerovi a nezapne flag
			// pokud se bude shodovat, potvrdí to homerovi, zapne flag a zapise do EXTMEM_CONFIG CRC
			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_FIRMWARE_CRC, (char*)&yoda_firmware_crc_calculated, EXTMEM_SIZEOF_YODA_FIRMWARE_CRC);

			// přepne flashFlag na 1
			flag = 1;
			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_FLASHFLAG, (char*)&flag, EXTMEM_SIZEOF_FLASHFLAG, true);

			// potvrdí end update
			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/yoda_firmware/upload_end", Byzance::_fullID);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("device_firmware", subtopic2) == 0){

			ByzanceLogger::debug("device_firmware END\n");

			ByzanceLogger::debug("Calculated device_firmware CRC is 0x%08X\n", device_firmware_crc_calculated);
			device_firmware_crc_counter = 0;
			device_firmware_size = 0;

			// TODO: tady by se měla vypočítaná hodnota CRC porovnat s přijatou
			// pokud se nebude shodovat, vyhodí chybu Homerovi
			// pokud se bude shodovat, potvrdí to homerovi a zapise do EXTMEM_CONFIG CRC
			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVICE_FIRMWARE_CRC, (char*)&device_firmware_crc_calculated, EXTMEM_SIZEOF_DEVICE_FIRMWARE_CRC);

			// potvrdí end update
			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device_firmware/upload_end", Byzance::_fullID);
			sprintf(response_payload, "ok");
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("yoda_backup", subtopic2) == 0){

			ByzanceLogger::debug("yoda_backup END\n");

			ByzanceLogger::debug("Calculated yoda_backup CRC is 0x%08X\n", yoda_backup_crc_calculated);
			yoda_backup_crc_counter = 0;
			yoda_backup_size = 0;

			// TODO: tady by se měla vypočítaná hodnota CRC porovnat s přijatou
			// pokud se nebude shodovat, vyhodí chybu Homerovi
			// pokud se bude shodovat, potvrdí to homerovi a zapise do EXTMEM_CONFIG CRC
			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BACKUP_CRC, (char*)&yoda_backup_crc_calculated, EXTMEM_SIZEOF_YODA_BACKUP_CRC);

			// potvrdí end update
			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/yoda_backup/upload_end", Byzance::_fullID);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("yoda_bootloader", subtopic2) == 0){

			ByzanceLogger::debug("yoda_bootloader END\n");

			ByzanceLogger::debug("Calculated yoda_bootloader CRC is 0x%08X\n", yoda_bootloader_crc_calculated);
			yoda_bootloader_crc_counter = 0;
			yoda_bootloader_size = 0;

			// yoda_bootloader CRC se zatim nikam neuklada

			ByzanceLogger::debug("MCU memory erasing...\n");

			// tady se promaže interní paměť
			// tady se z externí paměti zkopíruje binárka do interní

			// potvrdí end update
			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/yoda_bootloader/upload_end", Byzance::_fullID);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("device_bootloader", subtopic2) == 0){

			ByzanceLogger::debug("device_bootloader END\n");

			ByzanceLogger::debug("Calculated device_bootloader CRC is 0x%08X\n", device_bootloader_crc_calculated);
			device_bootloader_crc_counter = 0;
			device_bootloader_size = 0;

			// TODO: tady by se měla vypočítaná hodnota CRC porovnat s přijatou
			// pokud se nebude shodovat, vyhodí chybu Homerovi
			// pokud se bude shodovat, potvrdí to homerovi a zapise do EXTMEM_CONFIG CRC
			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BACKUP_CRC, (char*)&yoda_backup_crc_calculated, EXTMEM_SIZEOF_YODA_BACKUP_CRC);

			// potvrdí end update
			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device_bootloader/upload_end", Byzance::_fullID);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);
		}

	} else {

		uint32_t part = 0;
		part = atoi(subtopic3);

		if (strcmp("yoda_firmware", subtopic2) == 0){

			ByzanceLogger::debug("yoda_firmware part=%d\n", part);

			// v teto chvíli by měla být externí paměť promazaná z upload_start
			// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat
			Byzance::_extmem->write_data(EXTPART_YODA_FIRMWARE, (part*256), (char*)message.payload, message.payloadlen, false);

			// prepocita celkove CRC
			for(i=0; ((i<256)&&(yoda_firmware_crc_counter<yoda_firmware_size)); i++){
				yoda_firmware_crc_calculated+=((char*)message.payload)[i];;
				yoda_firmware_crc_counter++;
			}

			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/yoda_firmware/%d", Byzance::_fullID, (int)part);
			//Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("device_firmware", subtopic2) == 0){

			ByzanceLogger::debug("device_firmware part=%d\n", part);

			// v teto chvíli by měla být externí paměť promazaná z upload_start
			// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat
			Byzance::_extmem->write_data(EXTPART_DEVICE_FIRMWARE, (part*256), (char*)message.payload, message.payloadlen, false);

			// prepocita celkove CRC
			for(i=0; ((i<256)&&(device_firmware_crc_counter<device_firmware_size)); i++){
				device_firmware_crc_calculated+=((char*)message.payload)[i];;
				device_firmware_crc_counter++;
			}

			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device_firmware/%d", Byzance::_fullID, (int)part);
			//Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("yoda_backup", subtopic2) == 0){

			ByzanceLogger::debug("yoda_backup part=%d\n", part);

			// v teto chvíli by měla být externí paměť promazaná z upload_start
			// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat
			Byzance::_extmem->write_data(EXTPART_BACKUP_FIRMWARE, (part*256), (char*)message.payload, message.payloadlen, false);

			// prepocita celkove CRC
			for(i=0; ((i<256)&&(yoda_backup_crc_counter<yoda_backup_size)); i++){
				yoda_backup_crc_calculated+=((char*)message.payload)[i];;
				yoda_backup_crc_counter++;
			}

			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/yoda_backup/%d", Byzance::_fullID, (int)part);
			//Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("yoda_bootloader", subtopic2) == 0){

			ByzanceLogger::debug("yoda_bootloader part=%d\n", part);

			// v teto chvíli by měla být externí paměť promazaná z upload_start
			// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat
			// yoda bootloader i device bootloader se zatím ukládají do stejného místa na externí flashce
			Byzance::_extmem->write_data(EXTPART_BOOTLOADER, (part*256), (char*)message.payload, message.payloadlen, false);

			// prepocita celkove CRC
			for(i=0; ((i<256)&&(yoda_bootloader_crc_counter<yoda_bootloader_size)); i++){
				yoda_bootloader_crc_calculated+=((char*)message.payload)[i];;
				yoda_bootloader_crc_counter++;
			}

			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/yoda_bootloader/%d", Byzance::_fullID, (int)part);
			//Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("device_bootloader", subtopic2) == 0){

			ByzanceLogger::debug("device_bootloader part=%d\n", part);

			// v teto chvíli by měla být externí paměť promazaná z upload_start
			// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat
			// yoda bootloader i device bootloader se zatím ukládají do stejného místa na externí flashce
			Byzance::_extmem->write_data(EXTPART_BOOTLOADER, (part*256), (char*)message.payload, message.payloadlen, false);

			// prepocita celkove CRC
			for(i=0; ((i<256)&&(device_firmware_crc_counter<device_firmware_size)); i++){
				device_firmware_crc_calculated+=((char*)message.payload)[i];;
				device_firmware_crc_counter++;
			}

			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device_bootloader/%d", Byzance::_fullID, (int)part);

		}

		ByzanceLogger::debug("-------------------\n");

		Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);
	}


}

#endif
