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
	uint32_t correct = 0;

	struct_binary			bin;
	struct_mqtt				mqtt;
	struct_wifi_credentials	cred;
	struct_wifi_module		wifi;

	/********************************
	 *       BOOTLOADER
	 ********************************/
	erase	= 0;
	correct	= 0;
	// check if field should be set to default
	if(!forced){
		rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER, &bin, sizeof(struct_binary));
		if(!rc){

			if(struct_is_empty(&bin, sizeof(struct_binary))){
				serial.printf("%sBINARY bootloader is unknown\n", prefix);
				erase = 1;
			} else {

				/*
				 * NOW CHECK AND EVENTUALLY CORRECT VALUES
				 */
				if(bin.valid>1){
					bin.valid = 0;
					correct = 1;
				}
			}
		} else  {
			serial.printf("%sBINARY bootloader load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_bin(&bin);
		}
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER, &bin, sizeof(struct_binary));
		if(rc){
			serial.printf("%sBINARY bootloader %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			serial.printf("%sBINARY bootloader %s\n", prefix, correct?"corrected":"set to default");
		}
	}

	/********************************
	 *       FIRMWARE
	 ********************************/
	erase	= 0;
	correct	= 0;
	// check if field should be set to default
	if(!forced){
		rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &bin, sizeof(struct_binary));
		if(!rc){
			if(struct_is_empty(&bin, sizeof(struct_binary))){
				serial.printf("%sBINARY firmware is unknown\n", prefix);
				erase = 1;
			} else {

				/*
				 * NOW CHECK AND EVENTUALLY CORRECT VALUES
				 */
				if(bin.valid>1){
					bin.valid = 0;
					correct = 1;
				}
			}
		} else {
			serial.printf("%sBINARY firmware load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_bin(&bin);
		}
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &bin, sizeof(struct_binary));
		if(rc){
			serial.printf("%sBINARY firmware %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			serial.printf("%sBINARY firmware %s\n", prefix, correct?"corrected":"set to default");
		}
	}

	/********************************
	 *       BACKUP
	 ********************************/
	erase	= 0;
	correct	= 0;
	// check if field should be set to default
	if(!forced){
		rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &bin, sizeof(struct_binary));
		if(!rc){
			if(struct_is_empty(&bin, sizeof(struct_binary))){
				serial.printf("%sBINARY backup is unknown\n", prefix);
				erase = 1;
			} else {

				/*
				 * NOW CHECK AND EVENTUALLY CORRECT VALUES
				 */
				if(bin.valid>1){
					bin.valid = 0;
					correct = 1;
				}
			}
		} else {
			serial.printf("%sBINARY backup load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_bin(&bin);
		}
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &bin, sizeof(struct_binary));
		if(rc){
			serial.printf("%sBINARY backup %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			serial.printf("%sBINARY backup %s\n", prefix, correct?"corrected":"set to default");
		}
	}

	/********************************
	 *       BUFFER
	 ********************************/
	erase	= 0;
	correct	= 0;
	// check if field should be set to default
	if(!forced){
		rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &bin, sizeof(struct_binary));
		if(!rc){
			if(struct_is_empty(&bin, sizeof(struct_binary))){
				serial.printf("%sBINARY buffer is unknown\n", prefix);
				erase = 1;
			} else {

				/*
				 * NOW CHECK AND EVENTUALLY CORRECT VALUES
				 */
				if(bin.valid>1){
					bin.valid = 0;
					correct = 1;
				}
			}
		} else {
			serial.printf("%sBINARY backup load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_bin(&bin);
		}
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &bin, sizeof(struct_binary));
		if(rc){
			serial.printf("%sBINARY buffer %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			serial.printf("%sBINARY buffer %s\n", prefix, correct?"corrected":"set to default");
		}
	}

	/********************************
	 *       NORMAL MQTT
	 ********************************/
	erase	= 0;
	correct	= 0;
	// check if field should be set to default
	if(!forced){
		rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &mqtt, sizeof(struct_mqtt));
		if(!rc){
			if(struct_is_empty(&mqtt, sizeof(struct_mqtt))){
				serial.printf("%sMQTT normal connection is unknown\n", prefix);
				erase = 1;
			} else {

				/*
				 * NOW CHECK AND EVENTUALLY CORRECT VALUES
				 */

			}
		} else {
			serial.printf("%sMQTT normal connection load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_mqtt(&mqtt);
		}
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &mqtt, sizeof(struct_mqtt));
		if(rc){
			serial.printf("%sMQTT normal connection %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			serial.printf("%sMQTT normal connection %s\n", prefix, correct?"corrected":"set to default");
		}
	}

	/********************************
	 *       BACKUP MQTT
	 ********************************/
	erase	= 0;
	correct	= 0;
	// check if field should be set to default
	if(!forced){
		rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &mqtt, sizeof(struct_mqtt));
		if(!rc){
			if(struct_is_empty(&mqtt, sizeof(struct_mqtt))){
				serial.printf("%sMQTT backup connection is unknown\n", prefix);
				erase = 1;
			} else {

				/*
				 * NOW CHECK AND EVENTUALLY CORRECT VALUES
				 */

			}
		} else {
			serial.printf("%sMQTT backup connection load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_mqtt(&mqtt);
		}
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &mqtt, sizeof(struct_mqtt));
		if(rc){
			serial.printf("%sMQTT backup connection %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			serial.printf("%sMQTT backup connection %s\n", prefix, correct?"corrected":"set to default");
		}
	}

	/********************************
	 *       CONFIG
	 ********************************/
	erase	= 0;
	correct	= 0;
	// check if field should be set to default
	if(!forced){

		if(struct_is_empty(config, sizeof(struct_config_yoda))){
			serial.printf("%sCONFIG yoda is unknown\n", prefix);
			erase = 1;
		} else {

			/*
			 * NOW CHECK AND EVENTUALLY CORRECT VALUES
			 */
			if(config->trusted>_TRUSTED_LAST){
				config->trusted = DEFAULTS_CONF_TRUSTED;
				correct = 1;
			}
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_config_yoda(config);
		}

		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));
		if(rc){
			serial.printf("%sCONFIG yoda %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			serial.printf("%sCONFIG yoda set to default\n", prefix, correct?"corrected":"set to default");
		}
	}

	/********************************
	 *       WIFI CREDENTIALS
	 ********************************/
	erase	= 0;
	correct	= 0;
	// check if field should be set to default
	if(!forced){
		rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &cred, sizeof(struct_wifi_credentials));
		if(!rc){
			if(struct_is_empty(&cred, sizeof(struct_wifi_credentials))){
				serial.printf("%sWIFI credentials is unknown\n", prefix);
				erase = 1;
			} else {

				/*
				 * NOW CHECK AND EVENTUALLY CORRECT VALUES
				 */

			}
		} else {
			serial.printf("%sWIFI credentials load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_wifi_credentials(&cred);
		}
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &cred, sizeof(struct_wifi_credentials));
		if(rc){
			serial.printf("%sWIFI credentials %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			serial.printf("%sWIFI credentials %s\n", prefix, correct?"corrected":"set to default");
		}
	}

	/********************************
	 *       WIFI MODULE
	 ********************************/
	erase	= 0;
	correct	= 0;
	// check if field should be set to default
	if(!forced){
		rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_MODULE, &wifi, sizeof(struct_wifi_module));
		if(!rc){
			if(struct_is_empty(&wifi, sizeof(struct_wifi_module))){
				serial.printf("%sWIFI module is unknown\n", prefix);
				erase = 1;
			} else {

				/*
				 * NOW CHECK AND EVENTUALLY CORRECT VALUES
				 */

			}
		} else {
			serial.printf("%sWIFI module load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_wifi_module(&wifi);
		}
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_MODULE, &wifi, sizeof(struct_wifi_module));
		if(rc){
			serial.printf("%sWIFI module %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			serial.printf("%sWIFI module %s\n", prefix, correct?"corrected":"set to default");
		}
	}

	/********************************
	 *       DEVLIST COUNTER
	 ********************************/
	erase	= 0;
	correct	= 0;
	// check if field should be set to default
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

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			tmp32 = DEFAULTS_DEVLIST_COUNTER;
		}
		rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &tmp32, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		if(rc){
			serial.printf("%sDEVLIST %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			serial.printf("%sDEVLIST %s\n", prefix, correct?"corrected":"set to default");
		}
	}
}

#endif /* defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) */
