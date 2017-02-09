#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)

#include "yodaG2_bootloader_commands.h"
             
Bootloader_Command_t process_command(ExtMem *extmem, Serial &pc, DigitalOut &ledSys, string &cmd){

	uint32_t tmp32;
	uint32_t i = 0;

	// todo: define velikosti bufferu
	char buffer[256];

	/*
	 * HELP
	 */
	if (cmd.compare(BOOTLOADER_COMMAND_HELP) == 0){

		// without parameters
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_HELP, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_OVERVIEW, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_RESTART, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_VERSION_BOOTLOADER, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_VERSION_FIRMWARE, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_VERSION_BACKUP, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_VERSION_BUFFER, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_TARGET, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_FULLID, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_HASH, PERMISSION_READ);

		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_MEMSIZE_BOOTLOADER, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_MEMSIZE_FIRMWARE, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_MEMSIZE_BUFFER, PERMISSION_READ);

		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_FORMAT_INTMEM, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_FORMAT_EXTMEM, PERMISSION_READ);

		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_DEVLIST_CLEAR, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_DEVLIST_COUNTER, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_DEVLIST_LIST, PERMISSION_READ);

		// with and without parameters
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_NORMAL_MQTT_PORT, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD, PERMISSION_RW);

		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_BACKUP_MQTT_PORT, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD, PERMISSION_RW);

		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_WIFI_SSID, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_WIFI_PASSWORD, PERMISSION_RW);

		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_ALIAS, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_MAC, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_BOOTLOADER_REPORT, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_AUTOBACKUP, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_NETSOURCE, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_CONFIGURED, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_TIMESTAMP, PERMISSION_RW);

		// with parameter only
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_WIFIBRIDGE, PERMISSION_WRITE);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_WIFIPROGRAM, PERMISSION_WRITE);

	/*
	 * OVERVIEW OF SETTINGS
	 */
	} else if(cmd.compare(BOOTLOADER_COMMAND_OVERVIEW) == 0){

		char buffer[64];

		char version[4];
		char build_id[64];
		uint32_t timestamp;
		uint32_t size = 0;
		uint32_t crc = 0;

		// load bootloader variables
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_VERSION, version, EXTMEM_SIZEOF_BOOTLOADER_VERSION);		// load bootloader build id
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_BUILD_ID, build_id, EXTMEM_SIZEOF_BOOTLOADER_BUILD_ID);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_BUILD_TIMESTAMP, &timestamp, EXTMEM_SIZEOF_BOOTLOADER_BUILD_TIMESTAMP);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_BUILD_TIMESTAMP, &timestamp, EXTMEM_SIZEOF_BOOTLOADER_BUILD_TIMESTAMP);
		pc.printf("%s=%c%d.%d.%d, build_id=%s, build_timestamp=%u, size=%d, crc=0x%08X\n", BOOTLOADER_COMMAND_VERSION_BOOTLOADER, version[0], version[1], version[2], version[3], build_id, timestamp, size, crc);

		// load firmware variables
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_FIRMWARE_VERSION, version, EXTMEM_SIZEOF_FIRMWARE_VERSION);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_FIRMWARE_BUILD_ID, build_id, EXTMEM_SIZEOF_FIRMWARE_BUILD_ID);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_FIRMWARE_BUILD_TIMESTAMP, &timestamp, EXTMEM_SIZEOF_FIRMWARE_BUILD_TIMESTAMP);
		pc.printf("%s=%c%d.%d.%d, build_id=%s, build_timestamp=%u, size=%d, crc=0x%08X\n", BOOTLOADER_COMMAND_VERSION_FIRMWARE, version[0], version[1], version[2], version[3], build_id, timestamp, size, crc);

		// load backup variables
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_VERSION, version, EXTMEM_SIZEOF_BACKUP_VERSION);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_BUILD_ID, build_id, EXTMEM_SIZEOF_BACKUP_BUILD_ID);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_BUILD_TIMESTAMP, &timestamp, EXTMEM_SIZEOF_BACKUP_BUILD_TIMESTAMP);
		pc.printf("%s=%c%d.%d.%d, build_id: %s, build_timestamp: %u, size=%d, crc=0x%08X\n", BOOTLOADER_COMMAND_VERSION_BACKUP, version[0], version[1], version[2], version[3], build_id, timestamp, size, crc);

		// load buffer variables
		// todo: nacist data
		pc.printf("%s=%c%d.%d.%d, build_id: %s, build_timestamp: %u, size=%d, crc=0x%08X\n", BOOTLOADER_COMMAND_VERSION_BUFFER, version[0], version[1], version[2], version[3], build_id, timestamp, size, crc);

		// target
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_TARGET, "BYZANCE_YODAG2");

		// fullid
		char full_id[32];
		get_full_id(full_id);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_FULLID, full_id);

		// hash
		uint32_t hash = 0;
		hash = get_chip_hash();
		pc.printf("%s=0x%08X\n", BOOTLOADER_COMMAND_HASH, hash);

		// memsize
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_MEMSIZE_BOOTLOADER, MEMSIZE_BOOTLOADER);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_MEMSIZE_FIRMWARE, MEMSIZE_FIRMWARE);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_MEMSIZE_BUFFER, MEMSIZE_BUFFER);

		// normal connection
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_HOSTNAME, &buffer, EXTMEM_SIZEOF_NORMAL_MQTT_HOSTNAME);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME, buffer);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_PORT, &tmp32, EXTMEM_SIZEOF_NORMAL_MQTT_PORT);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_NORMAL_MQTT_PORT, tmp32);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_USERNAME, &buffer, EXTMEM_SIZEOF_NORMAL_MQTT_USERNAME);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME, buffer);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_PASSWORD, &buffer, EXTMEM_SIZEOF_NORMAL_MQTT_PASSWORD);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD, buffer);

		// backup connection
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_HOSTNAME, &buffer, EXTMEM_SIZEOF_BACKUP_MQTT_HOSTNAME);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME, buffer);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_PORT, &tmp32, EXTMEM_SIZEOF_BACKUP_MQTT_PORT);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_BACKUP_MQTT_PORT, tmp32);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_USERNAME, &buffer, EXTMEM_SIZEOF_BACKUP_MQTT_USERNAME);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME, buffer);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_PASSWORD, &buffer, EXTMEM_SIZEOF_BACKUP_MQTT_PASSWORD);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD, buffer);

		// wifi
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_SSID, &buffer, EXTMEM_SIZEOF_WIFI_SSID);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_WIFI_SSID, buffer);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_PASSWORD, &buffer, EXTMEM_SIZEOF_WIFI_PASSWORD);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_WIFI_PASSWORD, buffer);

		// devlist
		uint32_t cnt = 0;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &cnt, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_DEVLIST_COUNTER, cnt);
		device_item_struct tmp_dev;
		if(cnt==0){
			pc.printf("%s=empty\n", BOOTLOADER_COMMAND_DEVLIST_LIST);
		} else {
			pc.printf("%s:\n", BOOTLOADER_COMMAND_DEVLIST_LIST);
			// vypise ulozene zarizeni z extmem
			for(uint32_t i = 0; i<cnt; i++){
				extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + i*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));
				pc.printf("(%03d) %s, itf=%d, saved=%d, state=%d, timeout_cnt = %d\n", i, tmp_dev.full_id, tmp_dev.itf, tmp_dev.saved, tmp_dev.state, tmp_dev.timeout_cnt);
			}
		}

		// alias
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_ALIAS, &buffer, EXTMEM_SIZEOF_ALIAS);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_ALIAS, buffer);

		// mac address
		char mac_addr[64];
		get_mac_address(mac_addr);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_MAC, mac_addr);

		// bootloader report
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_REPORT, &tmp32, EXTMEM_SIZEOF_BOOTLOADER_REPORT);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_BOOTLOADER_REPORT, tmp32);

		// autobackup
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &tmp32, EXTMEM_SIZEOF_AUTOBACKUP);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_AUTOBACKUP, (unsigned int)tmp32);

		// netsource
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NETSOURCE, &tmp32, EXTMEM_SIZEOF_NETSOURCE);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_NETSOURCE, (unsigned int)tmp32);

		// configured
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_CONFIGURED, &tmp32, EXTMEM_SIZEOF_CONFIGURED);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_CONFIGURED, (unsigned int)tmp32);

		// timestamp
		time_t t = 0;
		time(&t);
		pc.printf("%s=%u\n", BOOTLOADER_COMMAND_TIMESTAMP, (unsigned int)t);

	/*
	 * RESTART
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_RESTART)) == 0){

		pc.printf("%s\n", BOOTLOADER_COMMAND_RESTART);
		wait_ms(100);
		HAL_NVIC_SystemReset();

	/*
	 * VERSION BOOTLOADER
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_VERSION_BOOTLOADER)) == 0){

		char version[4];
		char build_id[64];
		uint32_t timestamp = 0;
		uint32_t size = 0;
		uint32_t crc = 0;

		// load bootloader version
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_VERSION, version, EXTMEM_SIZEOF_BOOTLOADER_VERSION);

		// load bootloader build id
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_BUILD_ID, build_id, EXTMEM_SIZEOF_BOOTLOADER_BUILD_ID);

		// load bootloader build timestamp
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_BUILD_TIMESTAMP, &timestamp, EXTMEM_SIZEOF_BOOTLOADER_BUILD_TIMESTAMP);

		// load bootloader binary size
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_BUILD_TIMESTAMP, &timestamp, EXTMEM_SIZEOF_BOOTLOADER_BUILD_TIMESTAMP);

		pc.printf("%s=%c%d.%d.%d, build_id=%s, build_timestamp=%u, size=%d, crc=0x%08X\n", BOOTLOADER_COMMAND_VERSION_BOOTLOADER, version[0], version[1], version[2], version[3], build_id, timestamp, size, crc);

	/*
	 * VERSION FIRMWARE
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_VERSION_FIRMWARE)) == 0){

		char version[4];
		char build_id[64];
		uint32_t timestamp = 0;
		uint32_t size = 0;
		uint32_t crc = 0;

		// load firmware version
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_FIRMWARE_VERSION, version, EXTMEM_SIZEOF_FIRMWARE_VERSION);

		// load firmware build id
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_FIRMWARE_BUILD_ID, build_id, EXTMEM_SIZEOF_FIRMWARE_BUILD_ID);

		// load firmware build timestamp
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_FIRMWARE_BUILD_TIMESTAMP, &timestamp, EXTMEM_SIZEOF_FIRMWARE_BUILD_TIMESTAMP);

		pc.printf("%s=%c%d.%d.%d, build_id=%s, build_timestamp=%u, size=%d, crc=0x%08X\n", BOOTLOADER_COMMAND_VERSION_FIRMWARE, version[0], version[1], version[2], version[3], build_id, timestamp, size, crc);

	/*
	 * VERSION BACKUP
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_VERSION_BACKUP)) == 0){

		char version[4];
		char build_id[64];
		uint32_t timestamp = 0;
		uint32_t size = 0;
		uint32_t crc = 0;

		// load backup version
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_VERSION, version, EXTMEM_SIZEOF_BACKUP_VERSION);

		// load backup build id
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_BUILD_ID, build_id, EXTMEM_SIZEOF_BACKUP_BUILD_ID);

		// load backup build timestamp
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_BUILD_TIMESTAMP, &timestamp, EXTMEM_SIZEOF_BACKUP_BUILD_TIMESTAMP);

		pc.printf("%s=%c%d.%d.%d, build_id: %s, build_timestamp: %u, size=%d, crc=0x%08X\n", BOOTLOADER_COMMAND_VERSION_BACKUP, version[0], version[1], version[2], version[3], build_id, timestamp, size, crc);

	/*
	 * VERSION BUFFER
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_VERSION_BUFFER)) == 0){

		char version[4];
		char build_id[64];
		uint32_t timestamp = 0;
		uint32_t size = 0;
		uint32_t crc = 0;

		pc.printf("%s=%c%d.%d.%d, build_id: %s, build_timestamp: %u, size=%d, crc=0x%08X\n", BOOTLOADER_COMMAND_VERSION_BUFFER, version[0], version[1], version[2], version[3], build_id, timestamp, size, crc);

	/*
	 * TARGET
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_TARGET)) == 0){

		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_TARGET, "BYZANCE_YODAG2");

	/*
	 * FULLID
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_FULLID)) == 0){

		// fullid
		char full_id[32];
		get_full_id(full_id);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_FULLID, full_id);

	/*
	 * HASH
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_HASH)) == 0){

		uint32_t hash = 0;
		hash = get_chip_hash();
		pc.printf("%s=0x%08X\n", BOOTLOADER_COMMAND_HASH, hash);

	/*
	 * MEMSIZE BOOTLOADER
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_MEMSIZE_BOOTLOADER)) == 0){
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_MEMSIZE_BOOTLOADER, MEMSIZE_BOOTLOADER);
	/*
	 * MEMSIZE FIRMWARE
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_MEMSIZE_FIRMWARE)) == 0){
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_MEMSIZE_FIRMWARE, MEMSIZE_FIRMWARE);

	/*
	 * MEMSIZE BUFFER
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_MEMSIZE_BUFFER)) == 0){
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_MEMSIZE_BUFFER, MEMSIZE_BUFFER);

	/*
	 * FORMAT INTMEM
	 */
	} else if(cmd.compare(BOOTLOADER_COMMAND_FORMAT_INTMEM) == 0){

		pc.printf("It can take few seconds; wait until done. Formatting...\n");
		pc.printf("Not implemented yet\n");
		pc.printf("done!\n");
		pc.printf("========================\n");

	/*
	 * FORMAT EXTMEM
	 */
	} else if(cmd.compare(BOOTLOADER_COMMAND_FORMAT_EXTMEM) == 0){

		pc.printf("formatting %d sectors", SPIFLASH_SECTORS);

		for(i=0; i<SPIFLASH_SECTORS; i++){
			extmem->erase_sectors(i, 1);
			pc.printf(".");
		}

		pc.printf("\ndone!\n");

		set_defaults(extmem);

	/*
	 * DEVLIST CLEAR
	 */
	} else if (cmd.compare(BOOTLOADER_COMMAND_DEVLIST_CLEAR) == 0){
		uint32_t cnt = 0;
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &cnt, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		pc.printf("%s\n", BOOTLOADER_COMMAND_DEVLIST_CLEAR);

	/*
	 * DEVLIST COUNTER
	 */
	} else if (cmd.compare(BOOTLOADER_COMMAND_DEVLIST_COUNTER) == 0){
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &tmp32, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_DEVLIST_COUNTER, tmp32);

	/*
	 * DEVLIST LIST
	 */
	} else if (cmd.compare(BOOTLOADER_COMMAND_DEVLIST_LIST) == 0){
		uint32_t cnt = 0;
		device_item_struct tmp_dev;

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &cnt, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		if(cnt==0){
			pc.printf("%s=empty\n", BOOTLOADER_COMMAND_DEVLIST_LIST);
		} else {
			pc.printf("devlist_list:\n");
			// vypise ulozene zarizeni z extmem
			for(uint32_t i = 0; i<cnt; i++){
				extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + i*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));
				pc.printf("(%03d) %s, itf=%d, saved=%d, state=%d, timeout_cnt = %d\n", i, tmp_dev.full_id, tmp_dev.itf, tmp_dev.saved, tmp_dev.state, tmp_dev.timeout_cnt);
			}
		}

	/*
	 * NORMAL broker HOSTNAME
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME), BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME)+1);
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_HOSTNAME, (char*)arg.c_str(), EXTMEM_SIZEOF_NORMAL_MQTT_HOSTNAME);
				pc.printf("%s\n", arg.c_str());

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_HOSTNAME, &buffer, EXTMEM_SIZEOF_NORMAL_MQTT_HOSTNAME);
			pc.printf("%s\n", buffer);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * NORMAL broker PORT
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT), BOOTLOADER_COMMAND_NORMAL_MQTT_PORT) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_NORMAL_MQTT_PORT);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT)+1);
				tmp32 = atoi(arg.c_str());
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_PORT, &tmp32, EXTMEM_SIZEOF_NORMAL_MQTT_PORT);
				pc.printf("%d\n", tmp32);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_PORT, &tmp32, EXTMEM_SIZEOF_NORMAL_MQTT_PORT);
			pc.printf("%d\n", tmp32);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * NORMAL broker USERNAME
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME), BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME)+1);
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_USERNAME, (char*)arg.c_str(), EXTMEM_SIZEOF_NORMAL_MQTT_USERNAME);
				pc.printf("%s\n", arg.c_str());

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_USERNAME, &buffer, EXTMEM_SIZEOF_NORMAL_MQTT_USERNAME);
			pc.printf("%s\n", buffer);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * NORMAL broker PASSWORD
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD), BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD)+1);
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_PASSWORD, (char*)arg.c_str(), EXTMEM_SIZEOF_NORMAL_MQTT_PASSWORD);
				pc.printf("%s\n", arg.c_str());

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_PASSWORD, &buffer, EXTMEM_SIZEOF_NORMAL_MQTT_PASSWORD);
			pc.printf("%s\n", buffer);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * BACKUP broker HOSTNAME
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME), BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME)+1);
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_HOSTNAME, (char*)arg.c_str(), EXTMEM_SIZEOF_BACKUP_MQTT_HOSTNAME);
				pc.printf("%s\n", arg.c_str());

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_HOSTNAME, &buffer, EXTMEM_SIZEOF_BACKUP_MQTT_HOSTNAME);
			pc.printf("%s\n", buffer);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * BACKUP broker PORT
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT), BOOTLOADER_COMMAND_BACKUP_MQTT_PORT) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_BACKUP_MQTT_PORT);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT)+1);
				tmp32 = atoi(arg.c_str());
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_PORT, &tmp32, EXTMEM_SIZEOF_BACKUP_MQTT_PORT);
				pc.printf("%d\n", tmp32);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_PORT, &tmp32, EXTMEM_SIZEOF_BACKUP_MQTT_PORT);
			pc.printf("%d\n", tmp32);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * BACKUP broker USERNAME
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME), BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME)+1);
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_USERNAME, (char*)arg.c_str(), EXTMEM_SIZEOF_BACKUP_MQTT_USERNAME);
				pc.printf("%s\n", arg.c_str());

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_USERNAME, &buffer, EXTMEM_SIZEOF_BACKUP_MQTT_USERNAME);
			pc.printf("%s\n", buffer);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * BACKUP broker PASSWORD
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD), BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD)+1);
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_PASSWORD, (char*)arg.c_str(), EXTMEM_SIZEOF_BACKUP_MQTT_PASSWORD);
				pc.printf("%s\n", arg.c_str());

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_PASSWORD, &buffer, EXTMEM_SIZEOF_BACKUP_MQTT_PASSWORD);
			pc.printf("%s\n", buffer);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * WIFI SSID
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_WIFI_SSID), BOOTLOADER_COMMAND_WIFI_SSID) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_WIFI_SSID);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_WIFI_SSID)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_WIFI_SSID)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_WIFI_SSID)+1);
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_SSID, (char*)arg.c_str(), EXTMEM_SIZEOF_WIFI_SSID);
				pc.printf("%s\n", arg.c_str());

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_WIFI_SSID)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_SSID, &buffer, EXTMEM_SIZEOF_WIFI_SSID);
			pc.printf("%s\n", buffer);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * WIFI PASSWORD
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_WIFI_PASSWORD), BOOTLOADER_COMMAND_WIFI_PASSWORD) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_WIFI_PASSWORD);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_WIFI_PASSWORD)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_WIFI_PASSWORD)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_WIFI_PASSWORD)+1);
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_PASSWORD, (char*)arg.c_str(), EXTMEM_SIZEOF_WIFI_PASSWORD);
				pc.printf("%s\n", arg.c_str());

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_WIFI_PASSWORD)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_PASSWORD, &buffer, EXTMEM_SIZEOF_WIFI_PASSWORD);
			pc.printf("%s\n", buffer);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * ALIAS
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_ALIAS), BOOTLOADER_COMMAND_ALIAS) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_ALIAS);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_ALIAS)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_ALIAS)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_ALIAS)+1);
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_ALIAS, (char*)arg.c_str(), EXTMEM_SIZEOF_ALIAS);
				pc.printf("%s\n", arg.c_str());

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_ALIAS)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_ALIAS, &buffer, EXTMEM_SIZEOF_ALIAS);
			pc.printf("%s\n", buffer);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * MAC ADDRESS
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_MAC), BOOTLOADER_COMMAND_MAC) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_MAC);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_MAC)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_MAC)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_MAC)+1);
				/*
				tmp32 = atoi(arg.c_str());
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &tmp32, EXTMEM_SIZEOF_AUTOBACKUP);
				pc.printf("%d\n", tmp32);
				*/

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_MAC)){

			char mac_addr[32];
			get_mac_address(mac_addr);
			pc.printf("%s\n", mac_addr);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * BOOTLOADER REPORT
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_BOOTLOADER_REPORT), BOOTLOADER_COMMAND_BOOTLOADER_REPORT) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_BOOTLOADER_REPORT);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_BOOTLOADER_REPORT)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_BOOTLOADER_REPORT)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_BOOTLOADER_REPORT)+1);
				tmp32 = atoi(arg.c_str());
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_REPORT, &tmp32, EXTMEM_SIZEOF_BOOTLOADER_REPORT);
				pc.printf("%d\n", tmp32);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_BOOTLOADER_REPORT)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_REPORT, &tmp32, EXTMEM_SIZEOF_BOOTLOADER_REPORT);
			pc.printf("%d\n", tmp32);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * AUTOBACKUP
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_AUTOBACKUP), BOOTLOADER_COMMAND_AUTOBACKUP) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_AUTOBACKUP);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_AUTOBACKUP)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_AUTOBACKUP)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_AUTOBACKUP)+1);
				tmp32 = atoi(arg.c_str());
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &tmp32, EXTMEM_SIZEOF_AUTOBACKUP);
				pc.printf("%d\n", tmp32);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_AUTOBACKUP)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &tmp32, EXTMEM_SIZEOF_AUTOBACKUP);
			pc.printf("%d\n", tmp32);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * NETSOURCE
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_NETSOURCE), BOOTLOADER_COMMAND_NETSOURCE) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_NETSOURCE);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_NETSOURCE)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_NETSOURCE)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_NETSOURCE)+1);
				tmp32 = atoi(arg.c_str());
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_NETSOURCE, &tmp32, EXTMEM_SIZEOF_NETSOURCE);
				pc.printf("%d\n", tmp32);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_NETSOURCE)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NETSOURCE, &tmp32, EXTMEM_SIZEOF_NETSOURCE);
			pc.printf("%d\n", tmp32);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * CONFIGURED
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_CONFIGURED), BOOTLOADER_COMMAND_CONFIGURED) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_CONFIGURED);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_CONFIGURED)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_CONFIGURED)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_CONFIGURED)+1);
				tmp32 = atoi(arg.c_str());
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_CONFIGURED, &tmp32, EXTMEM_SIZEOF_CONFIGURED);
				pc.printf("%d\n", tmp32);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_CONFIGURED)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_CONFIGURED, &tmp32, EXTMEM_SIZEOF_CONFIGURED);
			pc.printf("%d\n", tmp32);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * TIMESTAMP
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_TIMESTAMP), BOOTLOADER_COMMAND_TIMESTAMP) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_TIMESTAMP);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_TIMESTAMP)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_TIMESTAMP)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_TIMESTAMP)+1);
				time_t timestamp = 0;
				timestamp = atoi(arg.c_str());
				set_time(timestamp);

				// nastavit timestamp
				pc.printf("%u\n", (unsigned int)timestamp);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_TIMESTAMP)){

			// precist timestamp
			time_t timestamp = 0;
			time(&timestamp);
			pc.printf("%u\n", (unsigned int)timestamp);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * WIFIBRIDGE
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_WIFIBRIDGE), BOOTLOADER_COMMAND_WIFIBRIDGE) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_WIFIBRIDGE);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_WIFIBRIDGE)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_WIFIBRIDGE)) == '='){

				// prepocte argument na cislo
				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_WIFIBRIDGE)+1);
				tmp32 = atoi(arg.c_str());

				// tu se zapne wifibridge
				__disable_irq();
				Serial wifi(WIFI_TX, WIFI_RX);
				DigitalOut pinRst(WIFI_RST);
				DigitalOut pinGP0(WIFI_GPIO0);

				wifi.baud(tmp32);

				pinGP0 = 1;
				pinRst = 1;

				pc.printf("%d\n", tmp32);

				while(1){
			        if(pc.readable()) {
			            wifi.putc(pc.getc());
			            ledSys =! ledSys;
			        }
			        if(wifi.readable()) {
			            pc.putc(wifi.getc());
			            ledSys =! ledSys;
			        }

				}

			} else {
				pc.printf("error\n");
			}

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * WIFIPROGRAM
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_WIFIPROGRAM), BOOTLOADER_COMMAND_WIFIPROGRAM) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_WIFIPROGRAM);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_WIFIPROGRAM)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_WIFIPROGRAM)) == '='){

				// prepocte argument na cislo
				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_WIFIPROGRAM)+1);
				tmp32 = atoi(arg.c_str());

				// tu se zapne wifiprogram
				__disable_irq();

				Serial wifi(WIFI_TX, WIFI_RX);
				DigitalOut pinRst(WIFI_RST);
				DigitalOut pinGP0(WIFI_GPIO0);

				wifi.baud(tmp32);
				pc.printf("%d\n", tmp32);

				pinGP0 = 1;
				pinRst = 1;
				wait_ms(1000);
				pinRst = 0;
				wait_ms(100);
				pinGP0 = 0;
				wait_ms(100);
				pinRst = 1;
				wait_ms(100);
				pinGP0 = 1;

				while(1){
			        if(pc.readable()) {
			            wifi.putc(pc.getc());
			            ledSys =! ledSys;
			        }
			        if(wifi.readable()) {
			            pc.putc(wifi.getc());
			            ledSys =! ledSys;
			        }
				}

			} else {
				pc.printf("error\n");
			}

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * UNSUPPORTED COMMAND
	 */
	} else {

		pc.printf("%s=error\n", cmd.c_str());
	}

	return BOOTLOADER_COMMAND_OK;
  
}

#endif /* defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) */
