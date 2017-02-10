#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)

#include "yodaG2_bootloader_defaults.h"

void set_defaults(ExtMem *extmem){

	uint32_t tmp32 = 0;
	char buffer[128];

	/*
	 * DEVICE ALIAS
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_ALIAS, buffer, EXTMEM_SIZEOF_ALIAS);
	if(buffer[0] == 0xFF){
		// default alias is full id
		get_full_id(buffer);
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_ALIAS, buffer, EXTMEM_SIZEOF_ALIAS);
	}

#ifdef NECHCI_TOTO
	/*
	 * DEVICE NORMAL HOSTNAME
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_HOSTNAME, buffer, EXTMEM_SIZEOF_NORMAL_MQTT_HOSTNAME);
	if(buffer[0] == 0xFF){
		strcpy(buffer, BOOTLOADER_DEFAULT_MQTT_HOSTNAME);
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_HOSTNAME, buffer, EXTMEM_SIZEOF_NORMAL_MQTT_HOSTNAME);
	}

	/*
	 * DEVICE BACKUP HOSTNAME
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_HOSTNAME, buffer, EXTMEM_SIZEOF_BACKUP_MQTT_HOSTNAME);
	if(buffer[0] == 0xFF){
		strcpy(buffer, BOOTLOADER_DEFAULT_MQTT_HOSTNAME);
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_HOSTNAME, buffer, EXTMEM_SIZEOF_BACKUP_MQTT_HOSTNAME);
	}

	/*
	 * DEVICE NORMAL PORT
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_PORT, &tmp32, EXTMEM_SIZEOF_NORMAL_MQTT_PORT);
	if(tmp32 == BOOTLOADER_UNKNOWN_VALUE){
		tmp32 = BOOTLOADER_DEFAULT_MQTT_PORT;
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_PORT, &tmp32, EXTMEM_SIZEOF_NORMAL_MQTT_PORT);
	}

	/*
	 * DEVICE BACKUP PORT
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_PORT, &tmp32, EXTMEM_SIZEOF_BACKUP_MQTT_PORT);
	if(tmp32 == BOOTLOADER_UNKNOWN_VALUE){
		tmp32 = BOOTLOADER_DEFAULT_MQTT_PORT;
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_PORT, &tmp32, EXTMEM_SIZEOF_BACKUP_MQTT_PORT);
	}

	/*
	 * DEVICE NORMAL USERNAME
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_USERNAME, buffer, EXTMEM_SIZEOF_NORMAL_MQTT_USERNAME);
	if(buffer[0] == 0xFF){
		strcpy(buffer, BOOTLOADER_DEFAULT_MQTT_USERNAME);
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_USERNAME, buffer, EXTMEM_SIZEOF_NORMAL_MQTT_USERNAME);
	}

	/*
	 * DEVICE BACKUP USERNAME
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_USERNAME, buffer, EXTMEM_SIZEOF_BACKUP_MQTT_USERNAME);
	if(buffer[0] == 0xFF){
		strcpy(buffer, BOOTLOADER_DEFAULT_MQTT_USERNAME);
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_USERNAME, buffer, EXTMEM_SIZEOF_BACKUP_MQTT_USERNAME);
	}

	/*
	 * DEVICE NORMAL PASSWORD
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_PASSWORD, buffer, EXTMEM_SIZEOF_NORMAL_MQTT_PASSWORD);
	if(buffer[0] == 0xFF){
		strcpy(buffer, BOOTLOADER_DEFAULT_MQTT_PASSWORD);
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_PASSWORD, buffer, EXTMEM_SIZEOF_NORMAL_MQTT_PASSWORD);
	}

	/*
	 * DEVICE BACKUP PASSWORD
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_PASSWORD, buffer, EXTMEM_SIZEOF_BACKUP_MQTT_PASSWORD);
	if(buffer[0] == 0xFF){
		strcpy(buffer, BOOTLOADER_DEFAULT_MQTT_PASSWORD);
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_PASSWORD, buffer, EXTMEM_SIZEOF_BACKUP_MQTT_PASSWORD);
	}
#endif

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
	 * BOOTLOADER REPORT
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_REPORT, &tmp32, EXTMEM_SIZEOF_BOOTLOADER_REPORT);
	if((tmp32 == BOOTLOADER_UNKNOWN_VALUE)||(tmp32 > 1)){
		tmp32 = BOOTLOADER_DEFAULT_REPORT;
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_REPORT, &tmp32, EXTMEM_SIZEOF_BOOTLOADER_REPORT);
	}

	/*
	 * BOOTLOADER CONFIGURED
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_CONFIGURED, &tmp32, EXTMEM_SIZEOF_CONFIGURED);
	if((tmp32 == BOOTLOADER_UNKNOWN_VALUE)||(tmp32 > 1)){
		tmp32 = BOOTLOADER_DEFAULT_CONFIGURED;
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_CONFIGURED, &tmp32, EXTMEM_SIZEOF_CONFIGURED);
	}

	/*
	 * DEVLIST COUNTER
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &tmp32, EXTMEM_SIZEOF_DEVLIST_COUNTER);
	if(tmp32 == BOOTLOADER_UNKNOWN_VALUE){
		tmp32 = 0;
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &tmp32, EXTMEM_SIZEOF_DEVLIST_COUNTER);
	}

	/*
	 * AUTOBACKUP
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &tmp32, EXTMEM_SIZEOF_AUTOBACKUP);
	if((tmp32 == BOOTLOADER_UNKNOWN_VALUE)||(tmp32 > 1)){
		tmp32 = BOOTLOADER_DEFAULT_AUTOBACKUP;
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &tmp32, EXTMEM_SIZEOF_AUTOBACKUP);
	}

	/*
	 * NETSOURCE
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NETSOURCE, &tmp32, EXTMEM_SIZEOF_NETSOURCE);
	if((tmp32 == BOOTLOADER_UNKNOWN_VALUE)||(tmp32 > 2)){
		tmp32 = BOOTLOADER_DEFAULT_NETSOURCE;
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_NETSOURCE, &tmp32, EXTMEM_SIZEOF_NETSOURCE);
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

	/*
	 * LAUNCHED
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_LAUNCHED, &tmp32, EXTMEM_SIZEOF_LAUNCHED);
	if(tmp32 == BOOTLOADER_UNKNOWN_VALUE){
		tmp32 = BOOTLOADER_DEFAULT_LAUNCHED;
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_LAUNCHED, &tmp32, EXTMEM_SIZEOF_LAUNCHED);
	}

	/*
	 * CLEAR BINARIES INFO
	 */
	clear_binary_info(extmem, EXTMEM_OFFSET_STRUCT_BOOTLOADER);
	clear_binary_info(extmem, EXTMEM_OFFSET_STRUCT_FIRMWARE);
	clear_binary_info(extmem, EXTMEM_OFFSET_STRUCT_BACKUP);
	clear_binary_info(extmem, EXTMEM_OFFSET_STRUCT_BUFFER);

	/*
	 * CLEAR MQTT configuration
	 */
	clear_mqtt_info(extmem, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL);
	clear_mqtt_info(extmem, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP);

}

/*
 * @param address - adress in extmem where binary structure is stored
 * @return 0 if ok, otherwise error code
 */
bool clear_binary_info(ExtMem *extmem, uint32_t address){

	binary_struct bin_tmp;
	uint32_t i = 0;
	uint32_t x = 0;

	// load binary struct
	extmem->read_data(EXTPART_CONFIG, address, &bin_tmp, sizeof(binary_struct));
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

		for(i=0; i<sizeof(bin_tmp.build_id); i++){
			bin_tmp.build_id[i]	= BOOTLOADER_DEFAULT_BIN_BUILD_ID;
		}
		bin_tmp.build_id[sizeof(bin_tmp.build_id)-1]	= 0x00; // termination zero

		for(i=0; i<sizeof(bin_tmp.name); i++){
			bin_tmp.name[i]		= BOOTLOADER_DEFAULT_BIN_NAME;
		}
		bin_tmp.name[sizeof(bin_tmp.name)-1]	= 0x00; // termination zero

		// save binary struct
		extmem->write_data(EXTPART_CONFIG, address, &bin_tmp, sizeof(binary_struct));

	}

	return 0;
}

bool clear_mqtt_info(ExtMem *extmem, uint32_t address){

	mqtt_struct tmp_mqtt;
	uint32_t i = 0;
	uint32_t x = 0;

	// load binary struct
	extmem->read_data(EXTPART_CONFIG, address, &tmp_mqtt, sizeof(mqtt_struct));
	for(i=0; i<sizeof(tmp_mqtt); i++){
		// increments x everytime byte of structure equals 0xFF -> uncleared memory
		if(((uint8_t*)&tmp_mqtt)[i] == 0xFF)x++;
	}

	// whole structure consists of 0xFF
	if(sizeof(tmp_mqtt)==x){

		// set default values
		strcpy(tmp_mqtt.hostname, BOOTLOADER_DEFAULT_MQTT_HOSTNAME);
		tmp_mqtt.port			= BOOTLOADER_DEFAULT_MQTT_PORT;
		strcpy(tmp_mqtt.username, BOOTLOADER_DEFAULT_MQTT_USERNAME);
		strcpy(tmp_mqtt.password, BOOTLOADER_DEFAULT_MQTT_PASSWORD);

		// save mqtt struct
		extmem->write_data(EXTPART_CONFIG, address, &tmp_mqtt, sizeof(mqtt_struct));

	}

	return 0;
}

#endif /* defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) */
