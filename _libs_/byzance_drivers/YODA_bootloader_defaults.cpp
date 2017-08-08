#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) || \
	defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)

#include "YODA_bootloader_defaults.h"

/*
 * flag 'forced' na konci:
 * - true -> je úplně jedno, co je ve flashce uloženo, vždy se to přebije defaultem
 * - false -> data se přebijou defaultem jenom v případě, že nejsou nastavena (0x00 nebo 0xFF)
 */
int set_defaults(ExtMem *extmem, struct_config_yoda *config, char* prefix, bool forced){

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
				DEFAULTS_LOG("%sBINARY bootloader is unknown\n", prefix);
				erase = 1;
			} else {

				/*
				 * NOW CHECK AND EVENTUALLY CORRECT VALUES
				 */
				if(bin.state>_BINSTRUCT_STATE_LAST){
					bin.state = DEFAULTS_BIN_STATE;
					correct = 1;
				}
			}
		} else  {
			DEFAULTS_LOG("%sBINARY bootloader load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_bin(&bin);
		}
		rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER, &bin, sizeof(struct_binary));
		if(rc){
			DEFAULTS_LOG("%sBINARY bootloader %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			DEFAULTS_LOG("%sBINARY bootloader %s\n", prefix, correct?"corrected":"set to default");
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
				DEFAULTS_LOG("%sBINARY firmware is unknown\n", prefix);
				erase = 1;
			} else {

				/*
				 * NOW CHECK AND EVENTUALLY CORRECT VALUES
				 */
				if(bin.state>_BINSTRUCT_STATE_LAST){
					bin.state = DEFAULTS_BIN_STATE;
					correct = 1;
				}
			}
		} else {
			DEFAULTS_LOG("%sBINARY firmware load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_bin(&bin);
		}
		rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &bin, sizeof(struct_binary));
		if(rc){
			DEFAULTS_LOG("%sBINARY firmware %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			DEFAULTS_LOG("%sBINARY firmware %s\n", prefix, correct?"corrected":"set to default");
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
				DEFAULTS_LOG("%sBINARY backup is unknown\n", prefix);
				erase = 1;
			} else {

				/*
				 * NOW CHECK AND EVENTUALLY CORRECT VALUES
				 */
				if(bin.state>_BINSTRUCT_STATE_LAST){
					bin.state = DEFAULTS_BIN_STATE;
					correct = 1;
				}
			}
		} else {
			DEFAULTS_LOG("%sBINARY backup load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_bin(&bin);
		}
		rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &bin, sizeof(struct_binary));
		if(rc){
			DEFAULTS_LOG("%sBINARY backup %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			DEFAULTS_LOG("%sBINARY backup %s\n", prefix, correct?"corrected":"set to default");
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
				DEFAULTS_LOG("%sBINARY buffer is unknown\n", prefix);
				erase = 1;
			} else {

				/*
				 * NOW CHECK AND EVENTUALLY CORRECT VALUES
				 */
				if(bin.state>_BINSTRUCT_STATE_LAST){
					bin.state = DEFAULTS_BIN_STATE;
					correct = 1;
				}
			}
		} else {
			DEFAULTS_LOG("%sBINARY backup load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_bin(&bin);
		}
		rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &bin, sizeof(struct_binary));
		if(rc){
			DEFAULTS_LOG("%sBINARY buffer %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			DEFAULTS_LOG("%sBINARY buffer %s\n", prefix, correct?"corrected":"set to default");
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
				DEFAULTS_LOG("%sMQTT normal connection is unknown\n", prefix);
				erase = 1;
			} else {

				/*
				 * NOW CHECK AND EVENTUALLY CORRECT VALUES
				 */

			}
		} else {
			DEFAULTS_LOG("%sMQTT normal connection load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_mqtt(&mqtt);
		}
		rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &mqtt, sizeof(struct_mqtt));
		if(rc){
			DEFAULTS_LOG("%sMQTT normal connection %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			DEFAULTS_LOG("%sMQTT normal connection %s\n", prefix, correct?"corrected":"set to default");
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
				DEFAULTS_LOG("%sMQTT backup connection is unknown\n", prefix);
				erase = 1;
			} else {

				/*
				 * NOW CHECK AND EVENTUALLY CORRECT VALUES
				 */

			}
		} else {
			DEFAULTS_LOG("%sMQTT backup connection load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_mqtt(&mqtt);
		}
		rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &mqtt, sizeof(struct_mqtt));
		if(rc){
			DEFAULTS_LOG("%sMQTT backup connection %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			DEFAULTS_LOG("%sMQTT backup connection %s\n", prefix, correct?"corrected":"set to default");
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
			DEFAULTS_LOG("%sCONFIG yoda is unknown\n", prefix);
			erase = 1;
		} else {

			/*
			 * NOW CHECK AND EVENTUALLY CORRECT VALUES
			 */
			if(config->flashflag==0xFFFFFFFF){
				config->flashflag = DEFAULTS_CONF_FLASHFLAG;
				correct = 1;
			}

			if(config->autobackup==0xFFFFFFFF){
				config->autobackup = DEFAULTS_CONF_AUTOBACKUP;
				correct = 1;
			}

			if(config->wd_enabled==0xFFFFFFFF){
				config->wd_enabled = DEFAULTS_CONF_WATCHDOG_ENABLED;
				correct = 1;
			}

			if(config->wd_time==0xFFFFFFFF){
				config->wd_time = DEFAULTS_CONF_WATCHDOG_TIME;
				correct = 1;
			}

			if(config->bootloader_report==0xFFFFFFFF){
				config->bootloader_report = DEFAULTS_CONF_BOOTLOADER_REPORT;
				correct = 1;
			}

			if(config->netsource==0xFFFFFFFF){
				config->netsource = DEFAULTS_CONF_NETSOURCE;
				correct = 1;
			}

			if(config->configured==0xFFFFFFFF){
				config->configured = DEFAULTS_CONF_CONFIGURED;
				correct = 1;
			}

			if(config->launched==0xFFFFFFFF){
				config->launched = DEFAULTS_CONF_LAUNCHED;
				correct = 1;
			}

			// alias must be composed of printable characters and must contain at least one termination byte
			uint8_t count_print = 0;
			uint8_t count_null	= 0;

			for(uint32_t i = 0; i<sizeof(config->alias); i++){

				// is printable ascii character?
				if(isprint(config->alias[i])){
					count_print++;

				// is termination byte?
				} else if(config->alias[i]==0x00){
					count_null++;
					break;
				} else {
					break;
				}
			}

			if(!(count_print>0)||!(count_null>0)){
				correct = 1;
			}

			if(config->trusted>_TRUSTED_LAST){
				config->trusted = DEFAULTS_CONF_TRUSTED;
				correct = 1;
			}

			if(config->backuptime==0xFFFFFFFF){
				config->backuptime = DEFAULTS_CONF_BACKUPTIME;
				correct = 1;
			}

			if(config->webview==0xFFFFFFFF){
				config->webview = DEFAULTS_CONF_WEBVIEW;
				correct = 1;
			}

			if(config->webport==0xFFFFFFFF){
				config->webport = DEFAULTS_CONF_WEBPORT;
				correct = 1;
			}

			if(config->timeoffset==0xFFFFFFFF){
				config->timeoffset = DEFAULTS_CONF_TIMEOFFSET;
				correct = 1;
			}

			if(config->timesync==0xFFFFFFFF){
				config->timesync = DEFAULTS_CONF_TIMESYNC;
				correct = 1;
			}

			if(config->lowpanbr==0xFFFFFFFF){
				config->lowpanbr = DEFAULTS_CONF_LOWPANBR;
				correct = 1;
			}

			if(config->restartbl==0xFFFFFFFF){
				config->restartbl = DEFAULTS_CONF_RESTARTBL;
				correct = 1;
			}
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_config_yoda(config);
		}
		rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));
		if(rc){
			DEFAULTS_LOG("%sCONFIG yoda %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			DEFAULTS_LOG("%sCONFIG yoda set to default\n", prefix, correct?"corrected":"set to default");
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
				DEFAULTS_LOG("%sWIFI credentials is unknown\n", prefix);
				erase = 1;
			} else {

				/*
				 * NOW CHECK AND EVENTUALLY CORRECT VALUES
				 */

			}
		} else {
			DEFAULTS_LOG("%sWIFI credentials load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_wifi_credentials(&cred);
		}
		rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &cred, sizeof(struct_wifi_credentials));
		if(rc){
			DEFAULTS_LOG("%sWIFI credentials %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			DEFAULTS_LOG("%sWIFI credentials %s\n", prefix, correct?"corrected":"set to default");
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
				DEFAULTS_LOG("%sWIFI module is unknown\n", prefix);
				erase = 1;
			} else {

				/*
				 * NOW CHECK AND EVENTUALLY CORRECT VALUES
				 */

			}
		} else {
			DEFAULTS_LOG("%sWIFI module load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_wifi_module(&wifi);
		}
		rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_MODULE, &wifi, sizeof(struct_wifi_module));
		if(rc){
			DEFAULTS_LOG("%sWIFI module %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			DEFAULTS_LOG("%sWIFI module %s\n", prefix, correct?"corrected":"set to default");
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
				DEFAULTS_LOG("%sDEVLIST is unknown\n", prefix);
				erase = 1;
			}
		} else {
			DEFAULTS_LOG("%sDEVLIST load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			tmp32 = DEFAULTS_DEVLIST_COUNTER;
		}
		rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &tmp32, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		if(rc){
			DEFAULTS_LOG("%sDEVLIST %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			DEFAULTS_LOG("%sDEVLIST %s\n", prefix, correct?"corrected":"set to default");
		}
	}

	return 0;
}

#endif /* TARGETS DEFINED */
