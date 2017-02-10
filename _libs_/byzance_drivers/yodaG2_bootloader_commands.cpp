#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)

#include "yodaG2_bootloader_commands.h"
             
boot_cmd_t process_command(ExtMem *extmem, Serial &pc, DigitalOut &ledSys, string &cmd){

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
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_INFO_BOOTLOADER, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_INFO_FIRMWARE, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_INFO_BACKUP, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_INFO_BUFFER, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_TARGET, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_FULLID, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_LAUNCH_RESET, PERMISSION_READ);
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

		binary_struct bin_tmp;

		// load and show BOOTLOADER info
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER, &bin_tmp, sizeof(binary_struct));
		show_binary_info(&bin_tmp, BOOTLOADER_COMMAND_INFO_BOOTLOADER, pc);

		// load and show FIRMWARE info
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &bin_tmp, sizeof(binary_struct));
		show_binary_info(&bin_tmp, BOOTLOADER_COMMAND_INFO_FIRMWARE, pc);

		// load and show BACKUP info
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &bin_tmp, sizeof(binary_struct));
		show_binary_info(&bin_tmp, BOOTLOADER_COMMAND_INFO_BACKUP, pc);

		// load and show BUFFER info
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &bin_tmp, sizeof(binary_struct));
		show_binary_info(&bin_tmp, BOOTLOADER_COMMAND_INFO_BUFFER, pc);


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

		mqtt_struct tmp_mqtt;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(mqtt_struct));
		show_mqtt_connection(&tmp_mqtt, "normal_mqtt", pc);

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(mqtt_struct));
		show_mqtt_connection(&tmp_mqtt, "backup_mqtt", pc);

		/*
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
		*/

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
	} else if ((cmd.compare(BOOTLOADER_COMMAND_INFO_BOOTLOADER)) == 0){

		binary_struct bin_tmp;

		// load and show BOOTLOADER info
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER, &bin_tmp, sizeof(binary_struct));
		show_binary_info(&bin_tmp, BOOTLOADER_COMMAND_INFO_BOOTLOADER, pc);

	/*
	 * VERSION FIRMWARE
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_INFO_FIRMWARE)) == 0){

		binary_struct bin_tmp;

		// load and show FIRMWARE info
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &bin_tmp, sizeof(binary_struct));
		show_binary_info(&bin_tmp, BOOTLOADER_COMMAND_INFO_FIRMWARE, pc);

	/*
	 * VERSION BACKUP
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_INFO_BACKUP)) == 0){

		binary_struct bin_tmp;

		// load and show BACKUP info
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &bin_tmp, sizeof(binary_struct));
		show_binary_info(&bin_tmp, BOOTLOADER_COMMAND_INFO_BACKUP, pc);

	/*
	 * VERSION BUFFER
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_INFO_BUFFER)) == 0){

		binary_struct bin_tmp;

		// load and show BUFFER info
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &bin_tmp, sizeof(binary_struct));
		show_binary_info(&bin_tmp, BOOTLOADER_COMMAND_INFO_BUFFER, pc);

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
	 * LAUNCH RESET
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_LAUNCH_RESET)) == 0){

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_LAUNCHED, &tmp32, EXTMEM_SIZEOF_LAUNCHED);
		tmp32 = 0;
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_LAUNCHED, &tmp32, EXTMEM_SIZEOF_LAUNCHED);

		pc.printf("%s=ok\n", BOOTLOADER_COMMAND_LAUNCH_RESET);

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

		for(i=0; i<SPIFLASH_SECTORS; i++){
			extmem->erase_sectors(i, 1);
			// during 0th iteration shows sector 1 etc.
			pc.printf("%s=%03d/%03d\n", BOOTLOADER_COMMAND_FORMAT_EXTMEM, i+1, SPIFLASH_SECTORS);
		}

		pc.printf("%s=done\n", BOOTLOADER_COMMAND_FORMAT_EXTMEM);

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

		mqtt_struct tmp_mqtt;

		pc.printf("%s=", BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME)+1);

				extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(mqtt_struct));
				strcpy(tmp_mqtt.hostname, (char*)arg.c_str());
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(mqtt_struct));

				pc.printf("%s\n", tmp_mqtt.hostname);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(mqtt_struct));
			pc.printf("%s\n", tmp_mqtt.hostname);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * NORMAL broker PORT
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT), BOOTLOADER_COMMAND_NORMAL_MQTT_PORT) == 0){

		mqtt_struct tmp_mqtt;

		pc.printf("%s=", BOOTLOADER_COMMAND_NORMAL_MQTT_PORT);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT)+1);
				tmp32 = atoi(arg.c_str());
				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_PORT, &tmp32, EXTMEM_SIZEOF_NORMAL_MQTT_PORT);
				extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(mqtt_struct));
				tmp_mqtt.port=tmp32;
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(mqtt_struct));
				pc.printf("%d\n", tmp_mqtt.port);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT)){

			//extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_PORT, &tmp32, EXTMEM_SIZEOF_NORMAL_MQTT_PORT);
			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(mqtt_struct));
			pc.printf("%d\n", tmp_mqtt.port);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * NORMAL broker USERNAME
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME), BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME) == 0){

		mqtt_struct tmp_mqtt;

		pc.printf("%s=", BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME)+1);

				extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(mqtt_struct));
				strcpy(tmp_mqtt.username, (char*)arg.c_str());
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(mqtt_struct));

				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_USERNAME, (char*)arg.c_str(), EXTMEM_SIZEOF_NORMAL_MQTT_USERNAME);
				pc.printf("%s\n", tmp_mqtt.username);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(mqtt_struct));
			pc.printf("%s\n", tmp_mqtt.username);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * NORMAL broker PASSWORD
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD), BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD) == 0){

		mqtt_struct tmp_mqtt;

		pc.printf("%s=", BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD)+1);

				extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(mqtt_struct));
				strcpy(tmp_mqtt.password, (char*)arg.c_str());
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(mqtt_struct));

				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_PASSWORD, (char*)arg.c_str(), EXTMEM_SIZEOF_NORMAL_MQTT_PASSWORD);
				pc.printf("%s\n", tmp_mqtt.password);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD)){

			//extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_PASSWORD, &buffer, EXTMEM_SIZEOF_NORMAL_MQTT_PASSWORD);

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(mqtt_struct));
			pc.printf("%s\n", tmp_mqtt.password);

			//pc.printf("%s\n", buffer);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * BACKUP broker HOSTNAME
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME), BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME) == 0){

		mqtt_struct tmp_mqtt;

		pc.printf("%s=", BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME)+1);

				extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(mqtt_struct));
				strcpy(tmp_mqtt.hostname, (char*)arg.c_str());
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(mqtt_struct));

				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_HOSTNAME, (char*)arg.c_str(), EXTMEM_SIZEOF_BACKUP_MQTT_HOSTNAME);
				pc.printf("%s\n", tmp_mqtt.hostname);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME)){

			//extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_HOSTNAME, &buffer, EXTMEM_SIZEOF_BACKUP_MQTT_HOSTNAME);
			//pc.printf("%s\n", buffer);¨

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(mqtt_struct));
			pc.printf("%s\n", tmp_mqtt.hostname);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * BACKUP broker PORT
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT), BOOTLOADER_COMMAND_BACKUP_MQTT_PORT) == 0){

		mqtt_struct tmp_mqtt;

		pc.printf("%s=", BOOTLOADER_COMMAND_BACKUP_MQTT_PORT);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT)+1);
				tmp32 = atoi(arg.c_str());
				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_PORT, &tmp32, EXTMEM_SIZEOF_BACKUP_MQTT_PORT);

				extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(mqtt_struct));
				tmp_mqtt.port=tmp32;
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(mqtt_struct));

				pc.printf("%d\n", tmp32);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT)){

			//extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_PORT, &tmp32, EXTMEM_SIZEOF_BACKUP_MQTT_PORT);
			//pc.printf("%d\n", tmp32);

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(mqtt_struct));
			pc.printf("%d\n", tmp_mqtt.port);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * BACKUP broker USERNAME
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME), BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME) == 0){

		mqtt_struct tmp_mqtt;

		pc.printf("%s=", BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME)+1);

				extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(mqtt_struct));
				strcpy(tmp_mqtt.username, (char*)arg.c_str());
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(mqtt_struct));

				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_USERNAME, (char*)arg.c_str(), EXTMEM_SIZEOF_BACKUP_MQTT_USERNAME);
				pc.printf("%s\n", tmp_mqtt.username);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(mqtt_struct));
			pc.printf("%s\n", tmp_mqtt.username);

			//extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_USERNAME, &buffer, EXTMEM_SIZEOF_BACKUP_MQTT_USERNAME);
			//pc.printf("%s\n", buffer);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * BACKUP broker PASSWORD
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD), BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD) == 0){

		mqtt_struct tmp_mqtt;

		pc.printf("%s=", BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD)+1);

				extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(mqtt_struct));
				strcpy(tmp_mqtt.password, (char*)arg.c_str());
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(mqtt_struct));

				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_PASSWORD, (char*)arg.c_str(), EXTMEM_SIZEOF_BACKUP_MQTT_PASSWORD);
				pc.printf("%s\n", tmp_mqtt.password);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD)){

			//extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_PASSWORD, &buffer, EXTMEM_SIZEOF_BACKUP_MQTT_PASSWORD);
			//pc.printf("%s\n", buffer);

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(mqtt_struct));
			pc.printf("%s\n", tmp_mqtt.password);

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

void show_binary_info(binary_struct *bin, const char* prefix, Serial &serial){
	serial.printf("%s=ver:\t%c%d.%d.%d\n", prefix, bin->version_name, bin->version_major, bin->version_minor, bin->version_patch);
	serial.printf("%s=size:\t%u\n", prefix, bin->size);
	serial.printf("%s=crc:\t0x%08X\n", prefix, bin->crc);
	serial.printf("%s=time:\t%u\n", prefix, bin->timestamp);
	serial.printf("%s=b_id:\t%s\n", prefix, bin->build_id);
	serial.printf("%s=name:\t%s\n", prefix, bin->name);
}

void show_mqtt_connection(mqtt_struct *mqtt, const char* prefix, Serial &serial){
	serial.printf("%s=host:\t%s\n", prefix, mqtt->hostname);
	serial.printf("%s=port:\t%d\n", prefix, mqtt->port);
	serial.printf("%s=user:\t%s\n", prefix, mqtt->username);
	serial.printf("%s=pass:\t%s\n", prefix, mqtt->password);
}

#endif /* defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) */
