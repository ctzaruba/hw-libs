#if defined(TARGET_BYZANCE_YODAG2)

#include "ConfigYodaG2.h"
#include "extmem_config.h"
#include "Byzance_YODAG2.h"

void ConfigYodaG2::Parse(MQTT::MessageData& md){
  
	MQTT::Message &message = md.message;

	// příchozí data si převedu na stringy
	string incomming_topic_name((char*) md.topicName.lenstring.data, md.topicName.lenstring.len);
	string incomming_payload((char*) message.payload, message.payloadlen);

    char response_topic_name[MQTT_MAX_TOPIC_SIZE];
	char response_payload[MQTT_MAX_PAYLOAD_SIZE];

	// defaultní odchozí payload je příchozí payload
	strncpy(response_payload, incomming_payload.c_str(), incomming_payload.length());
	response_payload[incomming_payload.length()] = '\0'; // terminacni nula, bez ni to samozrejme nefunguje

	char subtopic2[100];
	char subtopic3[100];

	uint32_t tmp32 = 0;
	int res;

	// načte druhý a třetí level topicu do proměnné
	res = get_subtopic(incomming_topic_name, subtopic2, 2);
	res = get_subtopic(incomming_topic_name, subtopic3, 3);

	// TODO: dodělat
	if (strcmp("firmware_autobackup", subtopic2) == 0) {

		if(strcmp("set", subtopic3) == 0){
			// odpoved je automaticky payload prichozi zpravy
			tmp32 = atoi(incomming_payload.c_str());
			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &tmp32, EXTMEM_SIZEOF_AUTOBACKUP);
		} else if (strcmp("get", subtopic3) == 0){
			Byzance::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &tmp32, EXTMEM_SIZEOF_AUTOBACKUP);
			sprintf(response_payload, "%d", (unsigned int)tmp32);
		}

		// (pro debug - cely nazev topicu pro publish je yoda_be:ff:ff:ff:ff:04/config_in/firmware_autobackup/set)
		sprintf(response_topic_name, "yoda_%s/config_out/firmware_autobackup/%s", Byzance::_fullID, subtopic3);
		Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

	// TODO: dodělat
	} else if (strcmp("datetime", subtopic2) == 0){

		time_t timestamp;

		if(strcmp("set", subtopic3) == 0){

			timestamp = atoi(incomming_payload.c_str());
			ByzanceLogger::debug("Setting timestamp to %d\n", timestamp);

			// todo: do loggeru přepočet na normální datum a čas

			set_time(timestamp);

			sprintf(response_payload, "ok");

		} else if (strcmp("get", subtopic3) == 0){
			time(&timestamp);
			ByzanceLogger::debug("Timestamp is = %d\n", (unsigned int)timestamp);
			sprintf(response_payload, "%d", (unsigned int) timestamp);
		}

		sprintf(response_topic_name, "yoda_%s/config_out/datetime/%s", Byzance::_fullID, subtopic3);
		Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

	// TODO: dodělat
	} else if (strcmp("version", subtopic2) == 0){

		if(strcmp("core", subtopic3) == 0){
			sprintf(response_payload, "%s: %d.%d.%d", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_SUBMINOR);
		} else if (strcmp("library", subtopic3) == 0){
			sprintf(response_payload, "%s: %d.%d.%d", (char*)BYZANCE_LIB_NAME, (unsigned int)BYZANCE_LIB_VERSION_MAJOR, (unsigned int)BYZANCE_LIB_VERSION_MINOR, (unsigned int)BYZANCE_LIB_VERSION_SUBMINOR);
		} else if(strcmp("bootloader", subtopic3) == 0){
			char bootloader_version[4];
			// načte z externí flashky verzi bootloaderu
			Byzance::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_VERSION, bootloader_version, EXTMEM_SIZEOF_BOOTLOADER_VERSION);
			sprintf(response_payload, "%c: %d.%d.%d", bootloader_version[0], (unsigned int)bootloader_version[1], (unsigned int)bootloader_version[2], (unsigned int)bootloader_version[3]);
		}

		snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/config_out/version/%s", Byzance::_fullID, subtopic3);
		Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

	// TODO: dodělat
	} else if (strcmp("firmware_timestamp", subtopic2) == 0){

		snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/config_out/firmware_datetime/%s", Byzance::_fullID, subtopic3);
		Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);
	}

  // TODO: vyhodit
	//Thread::wait(10);

}

#endif
