#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) || \
	defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)

#include "YODA_bootloader_defaults.h"

/*
 * flag 'forced' na konci:
 * - true -> je úplně jedno, co je ve flashce uloženo, vždy se to přebije defaultem
 * - false -> data se přebijou defaultem jenom v případě, že nejsou nastavena (0x00 nebo 0xFF)
 */
int set_defaults(ExtMem *extmem, char* prefix, bool forced){

	uint32_t tmp32	= 0;
	uint32_t rc		= 0;
	uint32_t erase	= 0;
	uint32_t correct = 0;

	struct_mqtt				mqtt;
	struct_wifi_credentials	cred;
	struct_wifi_module		wifi;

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
				DEFAULTS_TRACE("%sMQTT normal connection is unknown\n", prefix);
				erase = 1;
			} else {

				/*
				 * NOW CHECK AND EVENTUALLY CORRECT VALUES
				 */

			}
		} else {
			DEFAULTS_TRACE("%sMQTT normal connection load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_mqtt(&mqtt);
		}
		rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &mqtt, sizeof(struct_mqtt));
		if(rc){
			DEFAULTS_TRACE("%sMQTT normal connection %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			DEFAULTS_TRACE("%sMQTT normal connection %s\n", prefix, correct?"corrected":"set to default");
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
				DEFAULTS_TRACE("%sMQTT backup connection is unknown\n", prefix);
				erase = 1;
			} else {

				/*
				 * NOW CHECK AND EVENTUALLY CORRECT VALUES
				 */

			}
		} else {
			DEFAULTS_TRACE("%sMQTT backup connection load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_mqtt(&mqtt);
		}
		rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &mqtt, sizeof(struct_mqtt));
		if(rc){
			DEFAULTS_TRACE("%sMQTT backup connection %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			DEFAULTS_TRACE("%sMQTT backup connection %s\n", prefix, correct?"corrected":"set to default");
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
				DEFAULTS_TRACE("%sWIFI credentials is unknown\n", prefix);
				erase = 1;
			} else {

				/*
				 * NOW CHECK AND EVENTUALLY CORRECT VALUES
				 */

			}
		} else {
			DEFAULTS_TRACE("%sWIFI credentials load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_wifi_credentials(&cred);
		}
		rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &cred, sizeof(struct_wifi_credentials));
		if(rc){
			DEFAULTS_TRACE("%sWIFI credentials %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			DEFAULTS_TRACE("%sWIFI credentials %s\n", prefix, correct?"corrected":"set to default");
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
				DEFAULTS_TRACE("%sWIFI module is unknown\n", prefix);
				erase = 1;
			} else {

				/*
				 * NOW CHECK AND EVENTUALLY CORRECT VALUES
				 */

			}
		} else {
			DEFAULTS_TRACE("%sWIFI module load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_wifi_module(&wifi);
		}
		rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_MODULE, &wifi, sizeof(struct_wifi_module));
		if(rc){
			DEFAULTS_TRACE("%sWIFI module %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			DEFAULTS_TRACE("%sWIFI module %s\n", prefix, correct?"corrected":"set to default");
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
				DEFAULTS_TRACE("%sDEVLIST is unknown\n", prefix);
				erase = 1;
			}
		} else {
			DEFAULTS_TRACE("%sDEVLIST load problem\n", prefix);
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			tmp32 = DEFAULTS_DEVLIST_COUNTER;
		}
		rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &tmp32, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		if(rc){
			DEFAULTS_TRACE("%sDEVLIST %s ERROR (%d)\n", prefix, rc, correct?"corrected":"set to default");
		} else {
			DEFAULTS_TRACE("%sDEVLIST %s\n", prefix, correct?"corrected":"set to default");
		}
	}

	return 0;
}

#endif /* TARGETS DEFINED */
