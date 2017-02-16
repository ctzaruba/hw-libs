#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)

#include "yodaG2_bootloader_defaults.h"

void set_defaults(ExtMem *extmem, char* prefix, Serial &serial){

	uint32_t tmp32 = 0;
	char buffer[128];

#ifdef UZ_NECHCEME
	/*
	 * WIFI SSID
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_SSID, buffer, EXTMEM_SIZEOF_WIFI_SSID);
	if(buffer[0] == 0xFF){
		strcpy(buffer, BOOTLOADER_DEFAULT_WIFI_SSID);
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_SSID, buffer, EXTMEM_SIZEOF_WIFI_SSID);
	}

	/*
	 * WIFI PASSWORD
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_PASSWORD, buffer, EXTMEM_SIZEOF_WIFI_PASSWORD);
	if(buffer[0] == 0xFF){
		strcpy(buffer, BOOTLOADER_DEFAULT_WIFI_PASSWORD);
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_PASSWORD, buffer, EXTMEM_SIZEOF_WIFI_PASSWORD);
	}

	/*
	 * WIFI MAC
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_MAC, buffer, EXTMEM_SIZEOF_WIFI_MAC);

	uint32_t i	 = 0;
	uint32_t cnt = 0;

	// counts number of 0xFF chars in mac address
	// 0xFF is valid part of MAC adress
	for(i=0; i<EXTMEM_SIZEOF_WIFI_MAC; i++){
		if(buffer[i]==0xFF) cnt++;
	}

	// if all of chars are 0xFF, MAC address is not set
	// set given default value
	if(cnt==EXTMEM_SIZEOF_WIFI_MAC){

		// fill buffer
		for(i=0; i<EXTMEM_SIZEOF_WIFI_MAC; i++){
			buffer[i]=BOOTLOADER_DEFAULT_WIFI_MAC;
		}

		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_MAC, &tmp32, EXTMEM_SIZEOF_WIFI_MAC);
	}

	/*
	 * WIFI FIRMWARE
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_FIRMWARE, &tmp32, EXTMEM_SIZEOF_WIFI_FIRMWARE);
	if(tmp32 == BOOTLOADER_UNKNOWN_VALUE){
		tmp32 = BOOTLOADER_DEFAULT_WIFI_FIRMWARE;
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_FIRMWARE, &tmp32, EXTMEM_SIZEOF_WIFI_FIRMWARE);
	}

	/*
	 * WIFI ESPID
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_ESPID, &tmp32, EXTMEM_SIZEOF_WIFI_ESPID);
	if(tmp32 == BOOTLOADER_UNKNOWN_VALUE){
		tmp32 = BOOTLOADER_DEFAULT_WIFI_ESPID;
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_ESPID, &tmp32, EXTMEM_SIZEOF_WIFI_ESPID);
	}

	/*
	 * WIFI FLASHID
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_FLASHID, &tmp32, EXTMEM_SIZEOF_WIFI_FLASHID);
	if(tmp32 == BOOTLOADER_UNKNOWN_VALUE){
		tmp32 = BOOTLOADER_DEFAULT_WIFI_FLASHID;
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_FLASHID, &tmp32, EXTMEM_SIZEOF_WIFI_FLASHID);
	}

	/*
	 * WIFI FLASHSIZE
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_FLASHSIZE, &tmp32, EXTMEM_SIZEOF_WIFI_FLASHSIZE);
	if(tmp32 == BOOTLOADER_UNKNOWN_VALUE){
		tmp32 = BOOTLOADER_DEFAULT_WIFI_FLASHSIZE;
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_FLASHSIZE, &tmp32, EXTMEM_SIZEOF_WIFI_FLASHSIZE);
	}

	/*
	 * WIFI FLASHSPEED
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_FLASHSPEED, &tmp32, EXTMEM_SIZEOF_WIFI_FLASHSPEED);
	if(tmp32 == BOOTLOADER_UNKNOWN_VALUE){
		tmp32 = BOOTLOADER_DEFAULT_WIFI_FLASHSPEED;
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_FLASHSPEED, &tmp32, EXTMEM_SIZEOF_WIFI_FLASHSPEED);
	}
#endif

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
	if(tmp32 == BOOTLOADER_UNKNOWN_VALUE){
		tmp32 = BOOTLOADER_DEFAULT_DEVLIST_COUNTER;
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &tmp32, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		serial.printf("%sDEVLIST set to default\n", prefix);
	}

}

/*
 * @param address - adress in extmem where binary structure is stored
 * @return 0 if ok, otherwise error code
 */
Defaults_t clear_binary_info(ExtMem *extmem, uint32_t address){

	binary_struct bin_tmp;
	uint32_t i = 0;
	uint32_t x = 0;

	// load binary struct
	extmem->read_data(EXTPART_CONFIG, address, &bin_tmp, sizeof(binary_struct));

	// how many bytes from struct are 0xFF
	for(i=0; i<sizeof(bin_tmp); i++){
		// increments x everytime byte of structure equals 0xFF -> uncleared memory
		if(((uint8_t*)&bin_tmp)[i] == 0xFF)x++;
	}

	// whole structure consists of 0xFF
	if(sizeof(bin_tmp)==x){

		// set default values
		bin_tmp.version_name	= BOOTLOADER_DEFAULT_BIN_VERSION_NAME;
		bin_tmp.version_major	= BOOTLOADER_DEFAULT_BIN_VERSION_MAJOR;
		bin_tmp.version_minor	= BOOTLOADER_DEFAULT_BIN_VERSION_MINOR;
		bin_tmp.version_patch	= BOOTLOADER_DEFAULT_BIN_VERSION_PATCH;
		bin_tmp.size			= BOOTLOADER_DEFAULT_BIN_SIZE;
		bin_tmp.crc				= BOOTLOADER_DEFAULT_BIN_CRC;
		bin_tmp.timestamp		= BOOTLOADER_DEFAULT_BIN_TIMESTAMP;
		strcpy(bin_tmp.build_id, BOOTLOADER_DEFAULT_BIN_BUILD_ID);
		strcpy(bin_tmp.name, BOOTLOADER_DEFAULT_BIN_NAME);

		// save binary struct
		extmem->write_data(EXTPART_CONFIG, address, &bin_tmp, sizeof(binary_struct));

		return DEFAULTS_CHANGED;

	}

	return DEFAULTS_OK;
}

Defaults_t clear_mqtt_info(ExtMem *extmem, uint32_t address){

	mqtt_struct tmp_mqtt;
	uint32_t i = 0;
	uint32_t x = 0;

	// load binary struct
	extmem->read_data(EXTPART_CONFIG, address, &tmp_mqtt, sizeof(mqtt_struct));

	// how many bytes from struct are 0xFF
	for(i=0; i<sizeof(mqtt_struct); i++){
		// increments x everytime byte of structure equals 0xFF -> uncleared memory
		if(((uint8_t*)&tmp_mqtt)[i] == 0xFF)x++;
	}

	// whole structure consists of 0xFF
	if(sizeof(mqtt_struct)==x){

		// set default values
		strcpy(tmp_mqtt.hostname, BOOTLOADER_DEFAULT_MQTT_HOSTNAME);
		tmp_mqtt.port			= BOOTLOADER_DEFAULT_MQTT_PORT;
		strcpy(tmp_mqtt.username, BOOTLOADER_DEFAULT_MQTT_USERNAME);
		strcpy(tmp_mqtt.password, BOOTLOADER_DEFAULT_MQTT_PASSWORD);

		// save mqtt struct
		extmem->write_data(EXTPART_CONFIG, address, &tmp_mqtt, sizeof(mqtt_struct));

		return DEFAULTS_CHANGED;

	}

	return DEFAULTS_OK;
}

Defaults_t clear_config(ExtMem *extmem, uint32_t address){

	yoda_config_struct tmp_conf;
	uint32_t i = 0;
	uint32_t x = 0;

	extmem->read_data(EXTPART_CONFIG, address, &tmp_conf, sizeof(yoda_config_struct));

	// how many bytes from struct are 0xFF
	for(i=0; i<sizeof(yoda_config_struct); i++){
		// increments x everytime byte of structure equals 0xFF -> uncleared memory
		if(((uint8_t*)&tmp_conf)[i] == 0xFF)x++;
	}

	// whole structure consists of 0xFF
	if(sizeof(yoda_config_struct)==x){
		tmp_conf.flashflag 			= BOOTLOADER_DEFAULT_CONF_FLASHFLAG;
		tmp_conf.autobackup			= BOOTLOADER_DEFAULT_CONF_AUTOBACKUP;
		tmp_conf.mqtt_debug			= BOOTLOADER_DEFAULT_CONF_MQTT_DEBUG;
		tmp_conf.mqtt_debug_level	= BOOTLOADER_DEFAULT_CONF_MQTT_DEBUG_LEVEL;
		tmp_conf.bootloader_report	= BOOTLOADER_DEFAULT_CONF_BOOTLOADER_REPORT;
		tmp_conf.netsource			= BOOTLOADER_DEFAULT_CONF_NETSOURCE;
		tmp_conf.configured			= BOOTLOADER_DEFAULT_CONF_CONFIGURED;
		tmp_conf.launched			= BOOTLOADER_DEFAULT_CONF_LAUNCHED;

		strcpy(tmp_conf.alias, BOOTLOADER_DEFAULT_CONF_ALIAS);

		// save config
		extmem->write_data(EXTPART_CONFIG, address, &tmp_conf, sizeof(yoda_config_struct));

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

		tmp_wifi.firmware_name	= BOOTLOADER_DEFAULT_WIFI_VERSION_NAME;
		tmp_wifi.firmware_major = BOOTLOADER_DEFAULT_WIFI_VERSION_MAJOR;
		tmp_wifi.firmware_minor = BOOTLOADER_DEFAULT_WIFI_VERSION_MINOR;
		tmp_wifi.firmware_patch = BOOTLOADER_DEFAULT_WIFI_VERSION_PATCH;

		strcpy(tmp_wifi.mac, BOOTLOADER_DEFAULT_WIFI_MAC);

		tmp_wifi.espid			= BOOTLOADER_DEFAULT_WIFI_ESPID;
		tmp_wifi.flashid		= BOOTLOADER_DEFAULT_WIFI_FLASHID;
		tmp_wifi.flashsize		= BOOTLOADER_DEFAULT_WIFI_FLASHSIZE;
		tmp_wifi.flashspeed		= BOOTLOADER_DEFAULT_WIFI_FLASHSPEED;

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

		strcpy(tmp_credentials.ssid, BOOTLOADER_DEFAULT_WIFI_CRED_SSID);
		strcpy(tmp_credentials.pass, BOOTLOADER_DEFAULT_WIFI_CRED_PASSWORD);

		// save config
		extmem->write_data(EXTPART_CONFIG, address, &tmp_credentials, sizeof(struct_wifi_credentials));

		return DEFAULTS_CHANGED;

	}

	return DEFAULTS_OK;
}


#endif /* defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) */
