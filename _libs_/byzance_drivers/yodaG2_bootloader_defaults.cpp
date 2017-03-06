#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)

#include "yodaG2_bootloader_defaults.h"

/*
 * flag 'forced' na konci:
 * - true -> je úplně jedno, co je ve flashce uloženo, vždy se to přebije defaultem
 * - false -> data se přebijou defaultem jenom v případě, že nejsou nastavena (0x00 nebo 0xFF)
 */
void set_defaults(ExtMem *extmem, struct_config_yoda *config, char* prefix, Serial &serial, bool forced){

	uint32_t tmp32	= 0;
	uint32_t rc		= 0;
	uint32_t erase	= 0;

	struct_binary			bin;
	struct_mqtt				mqtt;
	struct_wifi_credentials	cred;
	struct_wifi_module		wifi;

	/*
	 * CLEAR BINARIES INFO
	 */
	// bootloader
	if(!forced){
		rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER, &bin, sizeof(struct_binary));
		if(!rc){
			if(struct_is_empty(&bin, sizeof(struct_binary))){
				serial.printf("%sBINARY bootloader is unknown\n", prefix);
				erase = 1;
			}
		} else  {
			serial.printf("%sBINARY bootloader load problem\n", prefix);
		}
	}

	if(erase||forced){
		erase = 0;
		defaults_struct_bin(&bin);
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER, &bin, sizeof(struct_binary));
		if(rc){
			serial.printf("%sBINARY bootloader set to default ERROR (%d)\n", prefix, rc);
		} else {
			serial.printf("%sBINARY bootloader set to default\n", prefix);
		}
	}

	// firmware
	if(!forced){
		rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &bin, sizeof(struct_binary));
		if(!rc){
			if(struct_is_empty(&bin, sizeof(struct_binary))){
				serial.printf("%sBINARY firmware is unknown\n", prefix);
				erase = 1;
			}
		} else {
			serial.printf("%sBINARY firmware load problem\n", prefix);
		}
	}

	if(erase||forced){
		erase = 0;
		defaults_struct_bin(&bin);
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &bin, sizeof(struct_binary));
		if(rc){
			serial.printf("%sBINARY firmware set to default ERROR (%d)\n", prefix, rc);
		} else {
			serial.printf("%sBINARY firmware set to default\n", prefix);
		}
	}

	// backup
	if(!forced){
		rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &bin, sizeof(struct_binary));
		if(!rc){
			if(struct_is_empty(&bin, sizeof(struct_binary))){
				serial.printf("%sBINARY backup is unknown\n", prefix);
				erase = 1;
			}
		} else {
			serial.printf("%sBINARY backup load problem\n", prefix);
		}
	}

	if(erase||forced){
		erase = 0;
		defaults_struct_bin(&bin);
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &bin, sizeof(struct_binary));
		if(rc){
			serial.printf("%sBINARY backup set to default ERROR (%d)\n", prefix, rc);
		} else {
			serial.printf("%sBINARY backup set to default\n", prefix);
		}
	}

	// buffer
	if(!forced){
		rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &bin, sizeof(struct_binary));
		if(!rc){
			if(struct_is_empty(&bin, sizeof(struct_binary))){
				serial.printf("%sBINARY buffer is unknown\n", prefix);
				erase = 1;
			}
		} else {
			serial.printf("%sBINARY backup load problem\n", prefix);
		}
	}

	if(erase||forced){
		erase = 0;
		defaults_struct_bin(&bin);
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &bin, sizeof(struct_binary));
		if(rc){
			serial.printf("%sBINARY buffer set to default ERROR (%d)\n", prefix, rc);
		} else {
			serial.printf("%sBINARY buffer set to default\n", prefix);
		}
	}

	/*
	 * CLEAR MQTT configuration
	 */
	// normal
	if(!forced){
		rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &mqtt, sizeof(struct_mqtt));
		if(!rc){
			if(struct_is_empty(&mqtt, sizeof(struct_mqtt))){
				serial.printf("%sMQTT normal connection is unknown\n", prefix);
				erase = 1;
			}
		} else {
			serial.printf("%sMQTT normal connection load problem\n", prefix);
		}
	}

	if(erase||forced){
		erase = 0;
		defaults_struct_mqtt(&mqtt);
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &mqtt, sizeof(struct_mqtt));
		if(rc){
			serial.printf("%sMQTT normal connection set to default ERROR (%d)\n", prefix, rc);
		} else {
			serial.printf("%sMQTT normal connection set to default\n", prefix);
		}
	}

	// backup
	if(!forced){
		rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &mqtt, sizeof(struct_mqtt));
		if(!rc){
			if(struct_is_empty(&mqtt, sizeof(struct_mqtt))){
				serial.printf("%sMQTT backup connection is unknown\n", prefix);
				erase = 1;
			}
		} else {
			serial.printf("%sMQTT backup connection load problem\n", prefix);
		}
	}

	if(erase||forced){
		erase = 0;
		defaults_struct_mqtt(&mqtt);
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &mqtt, sizeof(struct_mqtt));
		if(rc){
			serial.printf("%sMQTT backup connection set to default ERROR (%d)\n", prefix, rc);
		} else {
			serial.printf("%sMQTT backup connection set to default\n", prefix);
		}
	}

	/*
	 * CLEAR CONFIGURATION structure
	 */
	if(!forced){
		if(struct_is_empty(config, sizeof(struct_config_yoda))){
			serial.printf("%sCONFIG yoda is unknown\n", prefix);
			erase = 1;
		}
	}

	if(erase||forced){
		erase = 0;
		defaults_struct_config_yoda(config);
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));
		if(rc){
			serial.printf("%sCONFIG yoda set to default ERROR (%d)\n", prefix, rc);
		} else {
			serial.printf("%sCONFIG yoda set to default\n", prefix);
		}
	}

	/*
	 * CLEAR WIFI credentials structure
	 */
	if(!forced){
		rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &cred, sizeof(struct_wifi_credentials));
		if(!rc){
			if(struct_is_empty(&cred, sizeof(struct_wifi_credentials))){
				serial.printf("%sWIFI credentials is unknown\n", prefix);
				erase = 1;
			}
		} else {
			serial.printf("%sWIFI credentials load problem\n", prefix);
		}
	}

	if(erase||forced){
		erase = 0;
		defaults_struct_wifi_credentials(&cred);
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &cred, sizeof(struct_wifi_credentials));
		if(rc){
			serial.printf("%sWIFI credentials set to default ERROR (%d)\n", prefix, rc);
		} else {
			serial.printf("%sWIFI credentials set to default\n", prefix);
		}
	}

	/*
	 * CLEAR WIFI module structure
	 */
	if(!forced){
		rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_MODULE, &wifi, sizeof(struct_wifi_module));
		if(!rc){
			if(struct_is_empty(&wifi, sizeof(struct_wifi_module))){
				serial.printf("%sWIFI module is unknown\n", prefix);
				erase = 1;
			}
		} else {
			serial.printf("%sWIFI module load problem\n", prefix);
		}
	}

	if(erase||forced){
		erase = 0;
		defaults_struct_wifi_module(&wifi);
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_MODULE, &wifi, sizeof(struct_wifi_module));
		if(rc){
			serial.printf("%sWIFI module set to default ERROR (%d)\n", prefix, rc);
		} else {
			serial.printf("%sWIFI module set to default\n", prefix);
		}
	}

	/*
	 * DEVLIST_COUNTER
	 */
	if(!forced){
		rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &tmp32, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		if(!rc){
			if(tmp32 == DEFAULTS_UNKNOWN_VALUE){
				serial.printf("%sDEVLIST is unknown\n", prefix);
				erase = 1;
			}
		} else {
			serial.printf("%sDEVLIST load problem\n", prefix);
		}
	}

	if(erase||forced){
		erase = 0;
		tmp32 = DEFAULTS_DEVLIST_COUNTER;
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &tmp32, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		if(rc){
			serial.printf("%sDEVLIST set to default ERROR (%d)\n", prefix, rc);
		} else {
			serial.printf("%sDEVLIST set to default\n", prefix);
		}
	}

}

#endif /* defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) */
