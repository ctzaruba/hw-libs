#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) || \
	defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)

#include "YODA_bootloader_commands.h"
             
boot_cmd_t	process_command(ExtMem *extmem, struct_config_yoda *config, Serial &pc, DigitalOut &ledSys, string &cmd){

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
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_TRUSTED, PERMISSION_READ);

		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_MEMSIZE_BOOTLOADER, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_MEMSIZE_FIRMWARE, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_MEMSIZE_BUFFER, PERMISSION_READ);

		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_FORMAT_INTMEM, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_FORMAT_EXTMEM, PERMISSION_READ);

		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_FIRMWARE_BACKUP, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_FIRMWARE_RESTORE, PERMISSION_READ);

		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_SET_DEFAULTS, PERMISSION_READ);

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
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_WATCHDOG_ENABLED, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_WATCHDOG_TIME, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_AUTOBACKUP, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_NETSOURCE, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_CONFIGURED, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_TIMESTAMP, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_BACKUPTIME, PERMISSION_RW);

		// with parameter only
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_WIFIBRIDGE, PERMISSION_WRITE);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_WIFIPROGRAM, PERMISSION_WRITE);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_WIFIAP, PERMISSION_WRITE);

	/*
	 * OVERVIEW OF SETTINGS
	 */
	} else if(cmd.compare(BOOTLOADER_COMMAND_OVERVIEW) == 0){

		char buffer[64];

		struct_binary bin_tmp;

		// load and show BOOTLOADER info
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER, &bin_tmp, sizeof(struct_binary));
		sprintf(buffer, "%s=", BOOTLOADER_COMMAND_INFO_BOOTLOADER);
		show_binary(&bin_tmp);

		// load and show FIRMWARE info
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &bin_tmp, sizeof(struct_binary));
		sprintf(buffer, "%s=", BOOTLOADER_COMMAND_INFO_FIRMWARE);
		show_binary(&bin_tmp);

		// load and show BACKUP info
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &bin_tmp, sizeof(struct_binary));
		sprintf(buffer, "%s=", BOOTLOADER_COMMAND_INFO_BACKUP);
		show_binary(&bin_tmp);

		// load and show BUFFER info
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &bin_tmp, sizeof(struct_binary));
		sprintf(buffer, "%s=", BOOTLOADER_COMMAND_INFO_BUFFER);
		show_binary(&bin_tmp);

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

		// trusted
		pc.printf("%s=0x%08X\n", BOOTLOADER_COMMAND_TRUSTED, config->trusted);

		// memsize
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_MEMSIZE_BOOTLOADER, MEMSIZE_BOOTLOADER);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_MEMSIZE_FIRMWARE, MEMSIZE_FIRMWARE);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_MEMSIZE_BUFFER, MEMSIZE_BUFFER);

		struct_mqtt tmp_mqtt;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));
		show_mqtt_connection(&tmp_mqtt, "normal_mqtt", pc);

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));
		show_mqtt_connection(&tmp_mqtt, "backup_mqtt", pc);

		// wifi
		struct_wifi_credentials tmp_credentials;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_WIFI_SSID, tmp_credentials.ssid);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_WIFI_PASSWORD, tmp_credentials.pass);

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
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_ALIAS, config->alias);

		// mac address
		char mac_addr[64];
		get_mac_address(mac_addr);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_MAC, mac_addr);

		// bootloader report
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_BOOTLOADER_REPORT, (unsigned int)config->bootloader_report);

		// watchdog enabled
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_WATCHDOG_ENABLED, (unsigned int)config->wd_enabled);

		// watchdog time
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_WATCHDOG_TIME, (unsigned int)config->wd_time);

		// autobackup
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_AUTOBACKUP, (unsigned int)config->autobackup);

		// netsource
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_NETSOURCE, (unsigned int)config->netsource);

		// configured
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_CONFIGURED, (unsigned int)config->configured);

		// timestamp
		time_t t = 0;
		time(&t);
		pc.printf("%s=%u\n", BOOTLOADER_COMMAND_TIMESTAMP, (unsigned int)t);

		// backuptime
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_BACKUPTIME, (unsigned int)config->backuptime);

	/*
	 * RESTART
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_RESTART)) == 0){

		pc.printf("%s\n", BOOTLOADER_COMMAND_RESTART);
		wait_ms(100);
		HAL_NVIC_SystemReset();

	/*
	 * BOOTLOADER INFO
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_INFO_BOOTLOADER)) == 0){

		char buffer[32];
		struct_binary bin_tmp;

		// load and show BOOTLOADER info
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER, &bin_tmp, sizeof(struct_binary));
		sprintf(buffer, "%s=", BOOTLOADER_COMMAND_INFO_BOOTLOADER);
		show_binary(&bin_tmp);

	/*
	 * FIRMWARE INFO
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_INFO_FIRMWARE)) == 0){

		char buffer[32];
		struct_binary bin_tmp;

		// load and show FIRMWARE info
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &bin_tmp, sizeof(struct_binary));
		sprintf(buffer, "%s=", BOOTLOADER_COMMAND_INFO_FIRMWARE);
		show_binary(&bin_tmp);

	/*
	 * BACKUP INFO
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_INFO_BACKUP)) == 0){

		char buffer[32];
		struct_binary bin_tmp;

		// load and show BACKUP info
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &bin_tmp, sizeof(struct_binary));
		sprintf(buffer, "%s=", BOOTLOADER_COMMAND_INFO_BACKUP);
		show_binary(&bin_tmp);

	/*
	 * BUFFER INFO
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_INFO_BUFFER)) == 0){

		char buffer[32];
		struct_binary bin_tmp;

		// load and show BUFFER info
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &bin_tmp, sizeof(struct_binary));
		sprintf(buffer, "%s=", BOOTLOADER_COMMAND_INFO_BUFFER);
		show_binary(&bin_tmp);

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
	 * TRUSTED
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_TRUSTED)) == 0){

		pc.printf("%s=0x%08X\n", BOOTLOADER_COMMAND_HASH, config->trusted);

	/*
	 * LAUNCH RESET
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_LAUNCH_RESET)) == 0){

		config->launched = 0;
		//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));
		extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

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

		sprintf(buffer, "%s=", BOOTLOADER_COMMAND_FORMAT_EXTMEM);
		set_defaults(extmem, config, buffer, 1);

		pc.printf("%s=done\n", BOOTLOADER_COMMAND_FORMAT_EXTMEM);

	/*
	 * FIRMWARE BACKUP
	 */
	} else if(cmd.compare(BOOTLOADER_COMMAND_FIRMWARE_BACKUP) == 0){

		sprintf(buffer, "%s=", BOOTLOADER_COMMAND_FIRMWARE_BACKUP);

		int rc = 0;

		IntMem *intmem = NULL;
		intmem->init();


		rc = backup_firmware_prepare(extmem);
		if(rc==0){
			pc.printf("* Already backed up");
			return BOOTLOADER_COMMAND_OK;
		} else if (rc<0){
			pc.printf("* Backup fail %d", rc);
			return BOOTLOADER_COMMAND_ERROR;
		} else {

			int iter = 0;
			int total = rc;

			for(iter=0; iter<total; iter++){

				rc = backup_firmware_process(extmem, intmem, iter);
				if(rc){
					pc.printf("* backup iteration %d fail = %d\n", iter, rc);
					return BOOTLOADER_COMMAND_ERROR;
				}

				ledSys = ! ledSys;

			}

			rc = backup_firmware_finish(extmem);
			if(rc){
				pc.printf("* backup finish fail = %d\n", rc);
				return BOOTLOADER_COMMAND_ERROR;
			}

		}

		pc.printf("%s=done\n", BOOTLOADER_COMMAND_FIRMWARE_BACKUP);

	/*
	 * FIRMWARE RESTORE
	 */
	} else if(cmd.compare(BOOTLOADER_COMMAND_FIRMWARE_RESTORE) == 0){

		sprintf(buffer, "%s=", BOOTLOADER_COMMAND_FIRMWARE_RESTORE);

		uint32_t rc = 0;
		IntMem *intmem;
		intmem->init();

		rc = flash_firmware(MODE_RESTORE, extmem, intmem, ledSys);

		pc.printf("* Restore \t");
		if(rc){
			pc.printf("ERROR\n");
		} else {
			pc.printf("DONE\n");
		}

		pc.printf("%s=done\n", BOOTLOADER_COMMAND_FIRMWARE_RESTORE);

	/*
	 * SET DEFAULTS
	 */
	} else if(cmd.compare(BOOTLOADER_COMMAND_SET_DEFAULTS) == 0){

		sprintf(buffer, "%s=", BOOTLOADER_COMMAND_SET_DEFAULTS);
		set_defaults(extmem, config, buffer, 1);

		pc.printf("%s=done\n", BOOTLOADER_COMMAND_SET_DEFAULTS);

	/*
	 * DEVLIST CLEAR
	 */
	} else if (cmd.compare(BOOTLOADER_COMMAND_DEVLIST_CLEAR) == 0){
		uint32_t cnt = 0;
		//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &cnt, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &cnt, EXTMEM_SIZEOF_DEVLIST_COUNTER);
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

		struct_mqtt tmp_mqtt;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME)+1);

				strcpy(tmp_mqtt.hostname, (char*)arg.c_str());
				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));

				pc.printf("%s\n", tmp_mqtt.hostname);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME)){

			pc.printf("%s\n", tmp_mqtt.hostname);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * NORMAL broker PORT
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT), BOOTLOADER_COMMAND_NORMAL_MQTT_PORT) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_NORMAL_MQTT_PORT);

		struct_mqtt tmp_mqtt;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT)+1);
				tmp32 = atoi(arg.c_str());

				tmp_mqtt.port=tmp32;
				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));
				pc.printf("%d\n", tmp_mqtt.port);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT)){

			pc.printf("%d\n", tmp_mqtt.port);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * NORMAL broker USERNAME
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME), BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME);

		struct_mqtt tmp_mqtt;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME)+1);

				strcpy(tmp_mqtt.username, (char*)arg.c_str());
				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));

				pc.printf("%s\n", tmp_mqtt.username);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME)){

			pc.printf("%s\n", tmp_mqtt.username);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * NORMAL broker PASSWORD
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD), BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD);

		struct_mqtt tmp_mqtt;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD)+1);

				strcpy(tmp_mqtt.password, (char*)arg.c_str());
				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));
				pc.printf("%s\n", tmp_mqtt.password);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD)){

			pc.printf("%s\n", tmp_mqtt.password);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * BACKUP broker HOSTNAME
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME), BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME);

		struct_mqtt tmp_mqtt;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME)+1);

				strcpy(tmp_mqtt.hostname, (char*)arg.c_str());
				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

				pc.printf("%s\n", tmp_mqtt.hostname);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME)){

			pc.printf("%s\n", tmp_mqtt.hostname);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * BACKUP broker PORT
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT), BOOTLOADER_COMMAND_BACKUP_MQTT_PORT) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_BACKUP_MQTT_PORT);

		struct_mqtt tmp_mqtt;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT)+1);
				tmp32 = atoi(arg.c_str());

				tmp_mqtt.port=tmp32;
				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

				pc.printf("%d\n", tmp32);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT)){

			pc.printf("%d\n", tmp_mqtt.port);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * BACKUP broker USERNAME
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME), BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME);

		struct_mqtt tmp_mqtt;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME)+1);

				strcpy(tmp_mqtt.username, (char*)arg.c_str());
				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));
				pc.printf("%s\n", tmp_mqtt.username);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME)){

			pc.printf("%s\n", tmp_mqtt.username);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * BACKUP broker PASSWORD
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD), BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD);

		struct_mqtt tmp_mqtt;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD)+1);

				strcpy(tmp_mqtt.password, (char*)arg.c_str());
				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

				pc.printf("%s\n", tmp_mqtt.password);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD)){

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

		struct_wifi_credentials tmp_credentials;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_WIFI_SSID)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_WIFI_SSID)) == '='){

				strcpy(tmp_credentials.ssid, cmd.substr(strlen(BOOTLOADER_COMMAND_WIFI_SSID)+1).c_str());
				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));
				pc.printf("%s\n", tmp_credentials.ssid);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_WIFI_SSID)){

			pc.printf("%s\n", tmp_credentials.ssid);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * WIFI PASSWORD
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_WIFI_PASSWORD), BOOTLOADER_COMMAND_WIFI_PASSWORD) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_WIFI_PASSWORD);

		struct_wifi_credentials tmp_credentials;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_WIFI_PASSWORD)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_WIFI_PASSWORD)) == '='){

				strcpy(tmp_credentials.pass, cmd.substr(strlen(BOOTLOADER_COMMAND_WIFI_PASSWORD)+1).c_str());
				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));
				pc.printf("%s\n", tmp_credentials.pass);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_WIFI_PASSWORD)){

			pc.printf("%s\n", tmp_credentials.pass);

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

				strcpy(config->alias, (char*)cmd.substr(strlen(BOOTLOADER_COMMAND_ALIAS)+1).c_str());
				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				pc.printf("%s\n", config->alias);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_ALIAS)){

			pc.printf("%s\n", config->alias);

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
				pc.printf("not_implemented\n");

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

				tmp32 = atoi(cmd.substr(strlen(BOOTLOADER_COMMAND_BOOTLOADER_REPORT)+1).c_str());
				config->bootloader_report = tmp32;
				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				pc.printf("%d\n", config->bootloader_report);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_BOOTLOADER_REPORT)){

			pc.printf("%d\n", config->bootloader_report);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * WATCHDOG ENABLED
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_WATCHDOG_ENABLED), BOOTLOADER_COMMAND_WATCHDOG_ENABLED) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_WATCHDOG_ENABLED);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_WATCHDOG_ENABLED)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_WATCHDOG_ENABLED)) == '='){

				tmp32 = atoi(cmd.substr(strlen(BOOTLOADER_COMMAND_WATCHDOG_ENABLED)+1).c_str());
				config->wd_enabled = tmp32;
				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				pc.printf("%d\n", config->wd_enabled);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_WATCHDOG_ENABLED)){

			pc.printf("%d\n", config->wd_enabled);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * WATCHDOG TIME
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_WATCHDOG_TIME), BOOTLOADER_COMMAND_WATCHDOG_TIME) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_WATCHDOG_TIME);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_WATCHDOG_TIME)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_WATCHDOG_TIME)) == '='){

				tmp32 = atoi(cmd.substr(strlen(BOOTLOADER_COMMAND_WATCHDOG_TIME)+1).c_str());
				config->wd_time = tmp32;
				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				pc.printf("%d\n", config->wd_time);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_WATCHDOG_TIME)){

			pc.printf("%d\n", config->wd_time);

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

				tmp32 = atoi(cmd.substr(strlen(BOOTLOADER_COMMAND_AUTOBACKUP)+1).c_str());
				config->autobackup = tmp32;
				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				pc.printf("%d\n", config->autobackup);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_AUTOBACKUP)){

			pc.printf("%d\n", config->autobackup);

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

				tmp32 = atoi(cmd.substr(strlen(BOOTLOADER_COMMAND_NETSOURCE)+1).c_str());
				config->netsource = tmp32;
				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				pc.printf("%d\n", config->netsource);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_NETSOURCE)){

			pc.printf("%d\n", config->netsource);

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

				tmp32 = atoi(cmd.substr(strlen(BOOTLOADER_COMMAND_CONFIGURED)+1).c_str());
				config->configured = tmp32;
				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				pc.printf("%d\n", config->configured);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_CONFIGURED)){

			pc.printf("%d\n", config->configured);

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
	 * BACKUPTIME
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUPTIME), BOOTLOADER_COMMAND_BACKUPTIME) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_BACKUPTIME);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_BACKUPTIME)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_BACKUPTIME)) == '='){

				tmp32 = atoi(cmd.substr(strlen(BOOTLOADER_COMMAND_BACKUPTIME)+1).c_str());
				config->backuptime = tmp32;
				//extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				pc.printf("%d\n", config->backuptime);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_BACKUPTIME)){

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
	 * WIFIAP
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_WIFIAP), BOOTLOADER_COMMAND_WIFIAP) == 0){

		pc.printf("%s", BOOTLOADER_COMMAND_WIFIAP);

		//Serial wifi(WIFI_TX, WIFI_RX);
		DigitalOut pinRst(WIFI_RST);
		DigitalOut pinGP0(WIFI_GPIO0);

		// reset == 1 -> enable wifi
		pinRst = 1;
		pinGP0 = 1;

		// wait to boot
		wait_ms(1000);

		// GPIO0 pulse -> AP mode
		pinGP0 = 0;
		wait_ms(1100);
		pinGP0 = 1;


	/*
	 * UNSUPPORTED COMMAND
	 */
	} else {

		pc.printf("%s=error\n", cmd.c_str());
	}

	return BOOTLOADER_COMMAND_OK;
  
}

void show_mqtt_connection(struct_mqtt *mqtt, const char* prefix, Serial &serial){
	serial.printf("%s=host:\t%s\n", prefix, mqtt->hostname);
	serial.printf("%s=port:\t%d\n", prefix, mqtt->port);
	serial.printf("%s=user:\t%s\n", prefix, mqtt->username);
	serial.printf("%s=pass:\t%s\n", prefix, mqtt->password);
}

#endif /* TARGETS DEFINED */
