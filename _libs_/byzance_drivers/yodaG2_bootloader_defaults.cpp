#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)

#include "yodaG2_bootloader_defaults.h"

void set_defaults(ExtMem *extmem, char* prefix, Serial &serial){

	uint32_t tmp32 = 0;
	char buffer[128];

	Defaults_t rc;

	/*
	 * CLEAR BINARIES INFO
	 */
	rc = clear_binary_info(extmem, EXTMEM_OFFSET_STRUCT_BOOTLOADER);
	if(rc == DEFAULTS_CHANGED){
		serial.printf("%sBINARY bootloader set to default\n", prefix);
	}
	rc = clear_binary_info(extmem, EXTMEM_OFFSET_STRUCT_FIRMWARE);
	if(rc == DEFAULTS_CHANGED){
		serial.printf("%sBINARY firmware set to default\n", prefix);
	}
	rc = clear_binary_info(extmem, EXTMEM_OFFSET_STRUCT_BACKUP);
	if(rc == DEFAULTS_CHANGED){
		serial.printf("%sBINARY backup set to default\n", prefix);
	}
	rc = clear_binary_info(extmem, EXTMEM_OFFSET_STRUCT_BUFFER);
	if(rc == DEFAULTS_CHANGED){
		serial.printf("%sBINARY buffer set to default\n", prefix);
	}

	/*
	 * CLEAR MQTT configuration
	 */
	rc = clear_mqtt_info(extmem, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL);
	if(rc == DEFAULTS_CHANGED){
		serial.printf("%sMQTT normal connection set to default\n", prefix);
	}

	rc = clear_mqtt_info(extmem, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP);
	if(rc == DEFAULTS_CHANGED){
		serial.printf("%sMQTT backup connection set to default\n", prefix);
	}

	/*
	 * CLEAR CONFIGURATION structure
	 */
	rc = clear_config(extmem, EXTMEM_OFFSET_STRUCT_CONFIGURATION);
	if(rc == DEFAULTS_CHANGED){
		serial.printf("%sCONFIGURATION set to default\n", prefix);
	}

	/*
	 * CLEAR WIFI credentials structure
	 */
	rc = clear_wifi_credentials(extmem, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS);
	if(rc == DEFAULTS_CHANGED){
		serial.printf("%sWIFI CREDENTIALS set to default\n", prefix);
	}

	/*
	 * CLEAR WIFI MODULE structure
	 */
	rc = clear_wifi_info(extmem, EXTMEM_OFFSET_STRUCT_WIFI_MODULE);
	if(rc == DEFAULTS_CHANGED){
		serial.printf("%sWIFI MODULE set to default\n", prefix);
	}

	/*
	 * DEVLIST_COUNTER
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &tmp32, EXTMEM_SIZEOF_DEVLIST_COUNTER);
	if(tmp32 == DEFAULTS_UNKNOWN_VALUE){
		tmp32 = DEFAULTS_DEVLIST_COUNTER;
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &tmp32, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		serial.printf("%sDEVLIST set to default\n", prefix);
	}

}

/*
 * @param address - adress in extmem where binary structure is stored
 * @return 0 if ok, otherwise error code
 */
Defaults_t clear_binary_info(ExtMem *extmem, uint32_t address){

	struct_binary bin_tmp;
	uint32_t i = 0;
	uint32_t x = 0;

	// load binary struct
	extmem->read_data(EXTPART_CONFIG, address, &bin_tmp, sizeof(struct_binary));

	// how many bytes from struct are 0xFF
	for(i=0; i<sizeof(bin_tmp); i++){
		// increments x everytime byte of structure equals 0xFF -> uncleared memory
		if(((uint8_t*)&bin_tmp)[i] == 0xFF)x++;
	}

	// whole structure consists of 0xFF
	if(sizeof(bin_tmp)==x){

		// set default values
		bin_tmp.version_name	= DEFAULTS_BIN_VERSION_NAME;
		bin_tmp.version_major	= DEFAULTS_BIN_VERSION_MAJOR;
		bin_tmp.version_minor	= DEFAULTS_BIN_VERSION_MINOR;
		bin_tmp.version_patch	= DEFAULTS_BIN_VERSION_PATCH;
		bin_tmp.size			= DEFAULTS_BIN_SIZE;
		bin_tmp.crc				= DEFAULTS_BIN_CRC;
		bin_tmp.timestamp		= DEFAULTS_BIN_TIMESTAMP;
		strcpy(bin_tmp.build_id, DEFAULTS_BIN_BUILD_ID);
		strcpy(bin_tmp.name, DEFAULTS_BIN_NAME);

		// save binary struct
		extmem->write_data(EXTPART_CONFIG, address, &bin_tmp, sizeof(struct_binary));

		return DEFAULTS_CHANGED;

	}

	return DEFAULTS_OK;
}

Defaults_t clear_mqtt_info(ExtMem *extmem, uint32_t address){

	struct_mqtt tmp_mqtt;
	uint32_t i = 0;
	uint32_t x = 0;

	// load binary struct
	extmem->read_data(EXTPART_CONFIG, address, &tmp_mqtt, sizeof(struct_mqtt));

	// how many bytes from struct are 0xFF
	for(i=0; i<sizeof(struct_mqtt); i++){
		// increments x everytime byte of structure equals 0xFF -> uncleared memory
		if(((uint8_t*)&tmp_mqtt)[i] == 0xFF)x++;
	}

	// whole structure consists of 0xFF
	if(sizeof(struct_mqtt)==x){

		// set default values
		strcpy(tmp_mqtt.hostname, DEFAULTS_MQTT_HOSTNAME);
		tmp_mqtt.port			= DEFAULTS_MQTT_PORT;
		strcpy(tmp_mqtt.username, DEFAULTS_MQTT_USERNAME);
		strcpy(tmp_mqtt.password, DEFAULTS_MQTT_PASSWORD);

		// save mqtt struct
		extmem->write_data(EXTPART_CONFIG, address, &tmp_mqtt, sizeof(struct_mqtt));

		return DEFAULTS_CHANGED;

	}

	return DEFAULTS_OK;
}

Defaults_t clear_config(ExtMem *extmem, uint32_t address){

	struct_yoda_config tmp_conf;
	uint32_t i = 0;
	uint32_t x = 0;

	extmem->read_data(EXTPART_CONFIG, address, &tmp_conf, sizeof(struct_yoda_config));

	// how many bytes from struct are 0xFF
	for(i=0; i<sizeof(struct_yoda_config); i++){
		// increments x everytime byte of structure equals 0xFF -> uncleared memory
		if(((uint8_t*)&tmp_conf)[i] == 0xFF)x++;
	}

	// whole structure consists of 0xFF
	if(sizeof(struct_yoda_config)==x){
		tmp_conf.flashflag 			= DEFAULTS_CONF_FLASHFLAG;
		tmp_conf.autobackup			= DEFAULTS_CONF_AUTOBACKUP;
		tmp_conf.mqtt_debug			= DEFAULTS_CONF_MQTT_DEBUG;
		tmp_conf.mqtt_debug_level	= DEFAULTS_CONF_MQTT_DEBUG_LEVEL;
		tmp_conf.bootloader_report	= DEFAULTS_CONF_BOOTLOADER_REPORT;
		tmp_conf.netsource			= DEFAULTS_CONF_NETSOURCE;
		tmp_conf.configured			= DEFAULTS_CONF_CONFIGURED;
		tmp_conf.launched			= DEFAULTS_CONF_LAUNCHED;

		strcpy(tmp_conf.alias, DEFAULTS_CONF_ALIAS);

		// save config
		extmem->write_data(EXTPART_CONFIG, address, &tmp_conf, sizeof(struct_yoda_config));

		return DEFAULTS_CHANGED;

	}

	return DEFAULTS_OK;

}

Defaults_t clear_wifi_info(ExtMem *extmem, uint32_t address){

	struct_wifi_module tmp_wifi;
	uint32_t i = 0;
	uint32_t x = 0;

	extmem->read_data(EXTPART_CONFIG, address, &tmp_wifi, sizeof(struct_wifi_module));

	// how many bytes from struct are 0xFF
	for(i=0; i<sizeof(struct_wifi_module); i++){
		// increments x everytime byte of structure equals 0xFF -> uncleared memory
		if(((uint8_t*)&tmp_wifi)[i] == 0xFF)x++;
	}

	// whole structure consists of 0xFF
	if(sizeof(struct_wifi_module)==x){

		tmp_wifi.firmware_name	= DEFAULTS_WIFI_VERSION_NAME;
		tmp_wifi.firmware_major = DEFAULTS_WIFI_VERSION_MAJOR;
		tmp_wifi.firmware_minor = DEFAULTS_WIFI_VERSION_MINOR;
		tmp_wifi.firmware_patch = DEFAULTS_WIFI_VERSION_PATCH;

		strcpy(tmp_wifi.mac, DEFAULTS_WIFI_MAC);

		tmp_wifi.espid			= DEFAULTS_WIFI_ESPID;
		tmp_wifi.flashid		= DEFAULTS_WIFI_FLASHID;
		tmp_wifi.flashsize		= DEFAULTS_WIFI_FLASHSIZE;
		tmp_wifi.flashspeed		= DEFAULTS_WIFI_FLASHSPEED;

		// save config
		extmem->write_data(EXTPART_CONFIG, address, &tmp_wifi, sizeof(struct_wifi_module));

		return DEFAULTS_CHANGED;

	}

	return DEFAULTS_OK;
}

Defaults_t clear_wifi_credentials(ExtMem *extmem, uint32_t address){

	struct_wifi_credentials tmp_credentials;
	uint32_t i = 0;
	uint32_t x = 0;

	extmem->read_data(EXTPART_CONFIG, address, &tmp_credentials, sizeof(struct_wifi_credentials));

	// how many bytes from struct are 0xFF
	for(i=0; i<sizeof(struct_wifi_credentials); i++){
		// increments x everytime byte of structure equals 0xFF -> uncleared memory
		if(((uint8_t*)&tmp_credentials)[i] == 0xFF)x++;
	}

	// whole structure consists of 0xFF
	if(sizeof(struct_wifi_credentials)==x){

		strcpy(tmp_credentials.ssid, DEFAULTS_WIFI_CRED_SSID);
		strcpy(tmp_credentials.pass, DEFAULTS_WIFI_CRED_PASSWORD);

		// save config
		extmem->write_data(EXTPART_CONFIG, address, &tmp_credentials, sizeof(struct_wifi_credentials));

		return DEFAULTS_CHANGED;

	}

	return DEFAULTS_OK;
}


#endif /* defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) */
