#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) || \
	defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)

#include "YODA_bootloader_commands.h"
             
boot_cmd_t	process_command(ExtMem *extmem, IntMem *intmem, struct_config_yoda *config, DigitalOut &ledSys, string &cmd){

	uint32_t tmp32;
	uint32_t i = 0;

	// todo: define velikosti bufferu
	char buffer[256];

	/*
	 * HELP
	 */
	if (cmd.compare(BOOTLOADER_COMMAND_HELP) == 0){

		// without parameters
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_HELP, PERMISSION_READ);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_OVERVIEW, PERMISSION_READ);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_RESTART, PERMISSION_READ);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_INFO_BOOTLOADER, PERMISSION_READ);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_INFO_FIRMWARE, PERMISSION_READ);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_INFO_BACKUP, PERMISSION_READ);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_INFO_BUFFER, PERMISSION_READ);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_TARGET, PERMISSION_READ);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_FULLID, PERMISSION_READ);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_LAUNCH_RESET, PERMISSION_READ);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_HASH, PERMISSION_READ);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_TRUSTED, PERMISSION_READ);

		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_MEMSIZE_BOOTLOADER, PERMISSION_READ);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_MEMSIZE_FIRMWARE, PERMISSION_READ);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_MEMSIZE_BUFFER, PERMISSION_READ);

		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_FORMAT_INTMEM, PERMISSION_READ);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_FORMAT_EXTMEM, PERMISSION_READ);

		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_FIRMWARE_BACKUP, PERMISSION_READ);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_FIRMWARE_RESTORE, PERMISSION_READ);

		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_SET_DEFAULTS, PERMISSION_READ);

		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_DEVLIST_CLEAR, PERMISSION_READ);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_DEVLIST_COUNTER, PERMISSION_READ);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_DEVLIST_LIST, PERMISSION_READ);

		// with and without parameters
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_NORMAL_MQTT_PORT, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD, PERMISSION_RW);

		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_BACKUP_MQTT_PORT, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD, PERMISSION_RW);

		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_WIFI_SSID, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_WIFI_PASSWORD, PERMISSION_RW);

		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_ALIAS, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_MAC, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_BOOTLOADER_REPORT, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_WATCHDOG_ENABLED, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_WATCHDOG_TIME, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_AUTOBACKUP, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_NETSOURCE, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_CONFIGURED, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_TIMESTAMP, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_BACKUPTIME, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_WEBVIEW, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_WEBPORT, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_TIMEOFFSET, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_TIMESYNC, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_LOWPANBR, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_RESTARTBL, PERMISSION_RW);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_REVISION, PERMISSION_RW);

		// with parameter only
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_WIFIBRIDGE, PERMISSION_WRITE);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_WIFIPROGRAM, PERMISSION_WRITE);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_WIFIAP, PERMISSION_WRITE);

		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_UPLOAD_START, PERMISSION_WRITE);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_UPLOAD_DATA, PERMISSION_WRITE);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_UPLOAD_END, PERMISSION_WRITE);
		BOOTLOADER_COMMANDS_INFO("%s (%s)\n", BOOTLOADER_COMMAND_UPDATE, PERMISSION_WRITE);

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
		BOOTLOADER_COMMANDS_INFO("%s=%s\n", BOOTLOADER_COMMAND_TARGET, TOSTRING_TARGET(__BUILD_TARGET__));

		// fullid
		char full_id[32];
		get_fullid(full_id);
		BOOTLOADER_COMMANDS_INFO("%s=%s\n", BOOTLOADER_COMMAND_FULLID, full_id);

		// hash
		uint32_t hash = 0;
		hash = get_chip_hash();
		BOOTLOADER_COMMANDS_INFO("%s=0x%08X\n", BOOTLOADER_COMMAND_HASH, hash);

		// trusted
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_TRUSTED, config->trusted);

		// memsize
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_MEMSIZE_BOOTLOADER, MEMSIZE_BOOTLOADER);
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_MEMSIZE_FIRMWARE, MEMSIZE_FIRMWARE);
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_MEMSIZE_BUFFER, MEMSIZE_BUFFER);

		struct_mqtt tmp_mqtt;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));
		show_mqtt_connection(&tmp_mqtt, "normal_mqtt");

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));
		show_mqtt_connection(&tmp_mqtt, "backup_mqtt");

		// wifi
		struct_wifi_credentials tmp_credentials;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));
		BOOTLOADER_COMMANDS_INFO("%s=%s\n", BOOTLOADER_COMMAND_WIFI_SSID, tmp_credentials.ssid);
		BOOTLOADER_COMMANDS_INFO("%s=%s\n", BOOTLOADER_COMMAND_WIFI_PASSWORD, tmp_credentials.pass);

		// devlist
		uint32_t cnt = 0;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &cnt, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_DEVLIST_COUNTER, cnt);
		device_item_struct tmp_dev;
		if(cnt==0){
			BOOTLOADER_COMMANDS_INFO("%s=empty\n", BOOTLOADER_COMMAND_DEVLIST_LIST);
		} else {
			BOOTLOADER_COMMANDS_INFO("%s:\n", BOOTLOADER_COMMAND_DEVLIST_LIST);
			// vypise ulozene zarizeni z extmem
			for(uint32_t i = 0; i<cnt; i++){
				extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + i*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));
				BOOTLOADER_COMMANDS_INFO("(%03d) %s, itf=%d, saved=%d, state=%d, timeout_cnt = %d\n", i, tmp_dev.full_id, tmp_dev.itf, tmp_dev.saved, tmp_dev.state, tmp_dev.timeout_cnt);
			}
		}

		// alias
		BOOTLOADER_COMMANDS_INFO("%s=%s\n", BOOTLOADER_COMMAND_ALIAS, config->alias);

		// mac address
		char mac_addr[64];
		get_mac_address(mac_addr);
		BOOTLOADER_COMMANDS_INFO("%s=%s\n", BOOTLOADER_COMMAND_MAC, mac_addr);

		// bootloader report
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_BOOTLOADER_REPORT, (unsigned int)config->bootloader_report);

		// watchdog enabled
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_WATCHDOG_ENABLED, (unsigned int)config->wd_enabled);

		// watchdog time
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_WATCHDOG_TIME, (unsigned int)config->wd_time);

		// autobackup
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_AUTOBACKUP, (unsigned int)config->autobackup);

		// netsource
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_NETSOURCE, (unsigned int)config->netsource);

		// configured
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_CONFIGURED, (unsigned int)config->configured);

		// timestamp
		time_t t = 0;
		time(&t);
		BOOTLOADER_COMMANDS_INFO("%s=%u\n", BOOTLOADER_COMMAND_TIMESTAMP, (unsigned int)t);

		// backuptime
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_BACKUPTIME, (unsigned int)config->backuptime);

		// webview
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_WEBVIEW,		(unsigned int)config->webview);

		// webport
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_WEBPORT, 	(unsigned int)config->webport);

		// timeoffset
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_TIMEOFFSET, (unsigned int)config->timeoffset);

		// timesync
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_TIMESYNC, (unsigned int)config->timesync);

		// lowpanbr
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_LOWPANBR, (unsigned int)config->lowpanbr);

		// restartbl
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_RESTARTBL, (unsigned int)config->restartbl);

		// revision
		BOOTLOADER_COMMANDS_INFO("%s=%08X\n", BOOTLOADER_COMMAND_REVISION, (unsigned int)get_revision());

	/*
	 * RESTART
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_RESTART)) == 0){

		BOOTLOADER_COMMANDS_INFO("%s\n", BOOTLOADER_COMMAND_RESTART);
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

		BOOTLOADER_COMMANDS_INFO("%s=%s\n", BOOTLOADER_COMMAND_TARGET, "BYZANCE_YODAG2");

	/*
	 * FULLID
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_FULLID)) == 0){

		// fullid
		char full_id[32];
		get_fullid(full_id);
		BOOTLOADER_COMMANDS_INFO("%s=%s\n", BOOTLOADER_COMMAND_FULLID, full_id);

	/*
	 * HASH
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_HASH)) == 0){

		uint32_t hash = 0;
		hash = get_chip_hash();
		BOOTLOADER_COMMANDS_INFO("%s=0x%08X\n", BOOTLOADER_COMMAND_HASH, hash);

	/*
	 * TRUSTED
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_TRUSTED)) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=0x%08X\n", BOOTLOADER_COMMAND_HASH, config->trusted);

	/*
	 * LAUNCH RESET
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_LAUNCH_RESET)) == 0){

		config->launched = 0;
		extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

		BOOTLOADER_COMMANDS_INFO("%s=ok\n", BOOTLOADER_COMMAND_LAUNCH_RESET);

	/*
	 * MEMSIZE BOOTLOADER
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_MEMSIZE_BOOTLOADER)) == 0){
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_MEMSIZE_BOOTLOADER, MEMSIZE_BOOTLOADER);
	/*
	 * MEMSIZE FIRMWARE
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_MEMSIZE_FIRMWARE)) == 0){
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_MEMSIZE_FIRMWARE, MEMSIZE_FIRMWARE);

	/*
	 * MEMSIZE BUFFER
	 */
	} else if ((cmd.compare(BOOTLOADER_COMMAND_MEMSIZE_BUFFER)) == 0){
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_MEMSIZE_BUFFER, MEMSIZE_BUFFER);

	/*
	 * FORMAT INTMEM
	 */
	} else if(cmd.compare(BOOTLOADER_COMMAND_FORMAT_INTMEM) == 0){

		intmem->erase(INTPART_FIRMWARE, INTMEM_END);
		BOOTLOADER_COMMANDS_INFO("%s=done\n", BOOTLOADER_COMMAND_FORMAT_INTMEM);

	/*
	 * FORMAT EXTMEM
	 */
	} else if(cmd.compare(BOOTLOADER_COMMAND_FORMAT_EXTMEM) == 0){

		for(i=0; i<SPIFLASH_SECTORS; i++){
			extmem->erase_sectors(i, 1);
			// during 0th iteration shows sector 1 etc.
			BOOTLOADER_COMMANDS_INFO("%s=%03d/%03d\n", BOOTLOADER_COMMAND_FORMAT_EXTMEM, i+1, SPIFLASH_SECTORS);
		}

		sprintf(buffer, "%s=", BOOTLOADER_COMMAND_FORMAT_EXTMEM);
		set_defaults(extmem, config, buffer, 1);

		BOOTLOADER_COMMANDS_INFO("%s=done\n", BOOTLOADER_COMMAND_FORMAT_EXTMEM);

	/*
	 * FIRMWARE BACKUP
	 */
	} else if(cmd.compare(BOOTLOADER_COMMAND_FIRMWARE_BACKUP) == 0){

		sprintf(buffer, "%s=", BOOTLOADER_COMMAND_FIRMWARE_BACKUP);

		int rc = 0;

		rc = backup_firmware_prepare(extmem);
		if(rc==0){
			BOOTLOADER_COMMANDS_INFO("* Already backed up");
			return BOOTLOADER_COMMAND_OK;
		} else if (rc<0){
			BOOTLOADER_COMMANDS_INFO("* Backup fail %d", rc);
			return BOOTLOADER_COMMAND_ERROR;
		} else {

			int iter = 0;
			int total = rc;

			for(iter=0; iter<total; iter++){

				rc = backup_firmware_process(extmem, intmem, iter);
				if(rc){
					BOOTLOADER_COMMANDS_INFO("* backup iteration %d fail = %d\n", iter, rc);
					return BOOTLOADER_COMMAND_ERROR;
				}

				ledSys = ! ledSys;

			}

			rc = backup_firmware_finish(extmem);
			if(rc){
				BOOTLOADER_COMMANDS_INFO("* backup finish fail = %d\n", rc);
				return BOOTLOADER_COMMAND_ERROR;
			}

		}

		BOOTLOADER_COMMANDS_INFO("%s=done\n", BOOTLOADER_COMMAND_FIRMWARE_BACKUP);

	/*
	 * FIRMWARE RESTORE
	 */
	} else if(cmd.compare(BOOTLOADER_COMMAND_FIRMWARE_RESTORE) == 0){

		sprintf(buffer, "%s=", BOOTLOADER_COMMAND_FIRMWARE_RESTORE);

		uint32_t rc = 0;

		rc = flash_firmware(MODE_RESTORE, extmem, intmem, ledSys);

		BOOTLOADER_COMMANDS_INFO("* Restore \t");
		if(rc){
			BOOTLOADER_COMMANDS_INFO("ERROR\n");
		} else {
			BOOTLOADER_COMMANDS_INFO("DONE\n");
		}

		BOOTLOADER_COMMANDS_INFO("%s=done\n", BOOTLOADER_COMMAND_FIRMWARE_RESTORE);

	/*
	 * SET DEFAULTS
	 */
	} else if(cmd.compare(BOOTLOADER_COMMAND_SET_DEFAULTS) == 0){

		sprintf(buffer, "%s=", BOOTLOADER_COMMAND_SET_DEFAULTS);
		set_defaults(extmem, config, buffer, 1);

		BOOTLOADER_COMMANDS_INFO("%s=done\n", BOOTLOADER_COMMAND_SET_DEFAULTS);

	/*
	 * DEVLIST CLEAR
	 */
	} else if (cmd.compare(BOOTLOADER_COMMAND_DEVLIST_CLEAR) == 0){
		uint32_t cnt = 0;
		extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &cnt, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		BOOTLOADER_COMMANDS_INFO("%s\n", BOOTLOADER_COMMAND_DEVLIST_CLEAR);

	/*
	 * DEVLIST COUNTER
	 */
	} else if (cmd.compare(BOOTLOADER_COMMAND_DEVLIST_COUNTER) == 0){
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &tmp32, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		BOOTLOADER_COMMANDS_INFO("%s=%d\n", BOOTLOADER_COMMAND_DEVLIST_COUNTER, tmp32);

	/*
	 * DEVLIST LIST
	 */
	} else if (cmd.compare(BOOTLOADER_COMMAND_DEVLIST_LIST) == 0){
		uint32_t cnt = 0;
		device_item_struct tmp_dev;

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &cnt, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		if(cnt==0){
			BOOTLOADER_COMMANDS_INFO("%s=empty\n", BOOTLOADER_COMMAND_DEVLIST_LIST);
		} else {
			BOOTLOADER_COMMANDS_INFO("devlist_list:\n");
			// vypise ulozene zarizeni z extmem
			for(uint32_t i = 0; i<cnt; i++){
				extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + i*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));
				BOOTLOADER_COMMANDS_INFO("(%03d) %s, itf=%d, saved=%d, state=%d, timeout_cnt = %d\n", i, tmp_dev.full_id, tmp_dev.itf, tmp_dev.saved, tmp_dev.state, tmp_dev.timeout_cnt);
			}
		}

	/*
	 * NORMAL broker HOSTNAME
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME), BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME);

		struct_mqtt tmp_mqtt;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME)+1);

				strcpy(tmp_mqtt.hostname, (char*)arg.c_str());
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));

				BOOTLOADER_COMMANDS_INFO("%s\n", tmp_mqtt.hostname);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME)){

			BOOTLOADER_COMMANDS_INFO("%s\n", tmp_mqtt.hostname);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * NORMAL broker PORT
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT), BOOTLOADER_COMMAND_NORMAL_MQTT_PORT) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_NORMAL_MQTT_PORT);

		struct_mqtt tmp_mqtt;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT)+1);
				tmp32 = atoi(arg.c_str());

				tmp_mqtt.port=tmp32;
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));
				BOOTLOADER_COMMANDS_INFO("%d\n", tmp_mqtt.port);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT)){

			BOOTLOADER_COMMANDS_INFO("%d\n", tmp_mqtt.port);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * NORMAL broker USERNAME
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME), BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME);

		struct_mqtt tmp_mqtt;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME)+1);

				strcpy(tmp_mqtt.username, (char*)arg.c_str());
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));

				BOOTLOADER_COMMANDS_INFO("%s\n", tmp_mqtt.username);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME)){

			BOOTLOADER_COMMANDS_INFO("%s\n", tmp_mqtt.username);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * NORMAL broker PASSWORD
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD), BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD);

		struct_mqtt tmp_mqtt;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD)+1);

				strcpy(tmp_mqtt.password, (char*)arg.c_str());
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));
				BOOTLOADER_COMMANDS_INFO("%s\n", tmp_mqtt.password);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD)){

			BOOTLOADER_COMMANDS_INFO("%s\n", tmp_mqtt.password);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * BACKUP broker HOSTNAME
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME), BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME);

		struct_mqtt tmp_mqtt;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME)+1);

				strcpy(tmp_mqtt.hostname, (char*)arg.c_str());
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

				BOOTLOADER_COMMANDS_INFO("%s\n", tmp_mqtt.hostname);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME)){

			BOOTLOADER_COMMANDS_INFO("%s\n", tmp_mqtt.hostname);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * BACKUP broker PORT
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT), BOOTLOADER_COMMAND_BACKUP_MQTT_PORT) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_BACKUP_MQTT_PORT);

		struct_mqtt tmp_mqtt;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT)+1);
				tmp32 = atoi(arg.c_str());

				tmp_mqtt.port=tmp32;
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

				BOOTLOADER_COMMANDS_INFO("%d\n", tmp32);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT)){

			BOOTLOADER_COMMANDS_INFO("%d\n", tmp_mqtt.port);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * BACKUP broker USERNAME
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME), BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME);

		struct_mqtt tmp_mqtt;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME)+1);

				strcpy(tmp_mqtt.username, (char*)arg.c_str());
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));
				BOOTLOADER_COMMANDS_INFO("%s\n", tmp_mqtt.username);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME)){

			BOOTLOADER_COMMANDS_INFO("%s\n", tmp_mqtt.username);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * BACKUP broker PASSWORD
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD), BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD);

		struct_mqtt tmp_mqtt;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD)+1);

				strcpy(tmp_mqtt.password, (char*)arg.c_str());
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

				BOOTLOADER_COMMANDS_INFO("%s\n", tmp_mqtt.password);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD)){

			BOOTLOADER_COMMANDS_INFO("%s\n", tmp_mqtt.password);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * WIFI SSID
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_WIFI_SSID), BOOTLOADER_COMMAND_WIFI_SSID) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_WIFI_SSID);

		struct_wifi_credentials tmp_credentials;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_WIFI_SSID)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_WIFI_SSID)) == '='){

				strcpy(tmp_credentials.ssid, cmd.substr(strlen(BOOTLOADER_COMMAND_WIFI_SSID)+1).c_str());
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));
				BOOTLOADER_COMMANDS_INFO("%s\n", tmp_credentials.ssid);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_WIFI_SSID)){

			BOOTLOADER_COMMANDS_INFO("%s\n", tmp_credentials.ssid);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * WIFI PASSWORD
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_WIFI_PASSWORD), BOOTLOADER_COMMAND_WIFI_PASSWORD) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_WIFI_PASSWORD);

		struct_wifi_credentials tmp_credentials;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_WIFI_PASSWORD)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_WIFI_PASSWORD)) == '='){

				strcpy(tmp_credentials.pass, cmd.substr(strlen(BOOTLOADER_COMMAND_WIFI_PASSWORD)+1).c_str());
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));
				BOOTLOADER_COMMANDS_INFO("%s\n", tmp_credentials.pass);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_WIFI_PASSWORD)){

			BOOTLOADER_COMMANDS_INFO("%s\n", tmp_credentials.pass);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * ALIAS
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_ALIAS), BOOTLOADER_COMMAND_ALIAS) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_ALIAS);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_ALIAS)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_ALIAS)) == '='){

				strcpy(config->alias, (char*)cmd.substr(strlen(BOOTLOADER_COMMAND_ALIAS)+1).c_str());
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				BOOTLOADER_COMMANDS_INFO("%s\n", config->alias);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_ALIAS)){

			BOOTLOADER_COMMANDS_INFO("%s\n", config->alias);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * MAC ADDRESS
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_MAC), BOOTLOADER_COMMAND_MAC) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_MAC);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_MAC)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_MAC)) == '='){

				// expected in format XX:XX:XX:XX:XX:XX
				char saved_mac_ascii[32];
				char saved_mac_bytes[7];
				get_mac_address(saved_mac_ascii);

				mac_to_bytes(saved_mac_ascii, saved_mac_bytes);

				// some MAC addres is already set
				if((saved_mac_bytes[0]!=0xFF) || (saved_mac_bytes[1]!=0xFF) || (saved_mac_bytes[2]!=0xFF) || (saved_mac_bytes[3]!=0xFF) || (saved_mac_bytes[4]!=0xFF) || (saved_mac_bytes[5]!=0xFF)){
					BOOTLOADER_COMMANDS_INFO("mac already set: %02X:%02X:%02X:%02X:%02X:%02X\n", saved_mac_bytes[0], saved_mac_bytes[1], saved_mac_bytes[2], saved_mac_bytes[3], saved_mac_bytes[4], saved_mac_bytes[5]);

				// setting MAC for the first time
				} else {

					string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_MAC)+1);

					//BOOTLOADER_COMMANDS_INFO("arg: %s\n", arg.c_str());

					// raw data
					// 6 octets + termination null
					// todo define velikosti
					char received_mac_bytes[7];

					// string substr(pos, len)
					// expected in format XX:XX:XX:XX:XX:XX
					mac_to_bytes(arg.c_str(), received_mac_bytes);

					OTP::write(0, 0, received_mac_bytes[0]);
					OTP::write(0, 1, received_mac_bytes[1]);
					OTP::write(0, 2, received_mac_bytes[2]);
					OTP::write(0, 3, received_mac_bytes[3]);
					OTP::write(0, 4, received_mac_bytes[4]);
					OTP::write(0, 5, received_mac_bytes[5]);

					BOOTLOADER_COMMANDS_INFO("mac = %02X:%02X:%02X:%02X:%02X:%02X\n", received_mac_bytes[0], received_mac_bytes[1], received_mac_bytes[2], received_mac_bytes[3], received_mac_bytes[4], received_mac_bytes[5]);
				}

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_MAC)){

			// todo: define velikosti
			char mac_addr[32];
			get_mac_address(mac_addr);
			BOOTLOADER_COMMANDS_INFO("%s\n", mac_addr);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * BOOTLOADER REPORT
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_BOOTLOADER_REPORT), BOOTLOADER_COMMAND_BOOTLOADER_REPORT) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_BOOTLOADER_REPORT);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_BOOTLOADER_REPORT)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_BOOTLOADER_REPORT)) == '='){

				tmp32 = atoi(cmd.substr(strlen(BOOTLOADER_COMMAND_BOOTLOADER_REPORT)+1).c_str());
				config->bootloader_report = tmp32;
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				BOOTLOADER_COMMANDS_INFO("%d\n", config->bootloader_report);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_BOOTLOADER_REPORT)){

			BOOTLOADER_COMMANDS_INFO("%d\n", config->bootloader_report);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * WATCHDOG ENABLED
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_WATCHDOG_ENABLED), BOOTLOADER_COMMAND_WATCHDOG_ENABLED) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_WATCHDOG_ENABLED);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_WATCHDOG_ENABLED)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_WATCHDOG_ENABLED)) == '='){

				tmp32 = atoi(cmd.substr(strlen(BOOTLOADER_COMMAND_WATCHDOG_ENABLED)+1).c_str());
				config->wd_enabled = tmp32;
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				BOOTLOADER_COMMANDS_INFO("%d\n", config->wd_enabled);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_WATCHDOG_ENABLED)){

			BOOTLOADER_COMMANDS_INFO("%d\n", config->wd_enabled);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * WATCHDOG TIME
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_WATCHDOG_TIME), BOOTLOADER_COMMAND_WATCHDOG_TIME) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_WATCHDOG_TIME);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_WATCHDOG_TIME)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_WATCHDOG_TIME)) == '='){

				tmp32 = atoi(cmd.substr(strlen(BOOTLOADER_COMMAND_WATCHDOG_TIME)+1).c_str());
				config->wd_time = tmp32;
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				BOOTLOADER_COMMANDS_INFO("%d\n", config->wd_time);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_WATCHDOG_TIME)){

			BOOTLOADER_COMMANDS_INFO("%d\n", config->wd_time);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * AUTOBACKUP
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_AUTOBACKUP), BOOTLOADER_COMMAND_AUTOBACKUP) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_AUTOBACKUP);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_AUTOBACKUP)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_AUTOBACKUP)) == '='){

				tmp32 = atoi(cmd.substr(strlen(BOOTLOADER_COMMAND_AUTOBACKUP)+1).c_str());
				config->autobackup = tmp32;
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				BOOTLOADER_COMMANDS_INFO("%d\n", config->autobackup);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_AUTOBACKUP)){

			BOOTLOADER_COMMANDS_INFO("%d\n", config->autobackup);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * NETSOURCE
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_NETSOURCE), BOOTLOADER_COMMAND_NETSOURCE) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_NETSOURCE);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_NETSOURCE)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_NETSOURCE)) == '='){

				tmp32 = atoi(cmd.substr(strlen(BOOTLOADER_COMMAND_NETSOURCE)+1).c_str());
				config->netsource = tmp32;
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				BOOTLOADER_COMMANDS_INFO("%d\n", config->netsource);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_NETSOURCE)){

			BOOTLOADER_COMMANDS_INFO("%d\n", config->netsource);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * CONFIGURED
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_CONFIGURED), BOOTLOADER_COMMAND_CONFIGURED) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_CONFIGURED);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_CONFIGURED)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_CONFIGURED)) == '='){

				tmp32 = atoi(cmd.substr(strlen(BOOTLOADER_COMMAND_CONFIGURED)+1).c_str());
				config->configured = tmp32;
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				BOOTLOADER_COMMANDS_INFO("%d\n", config->configured);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_CONFIGURED)){

			BOOTLOADER_COMMANDS_INFO("%d\n", config->configured);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * TIMESTAMP
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_TIMESTAMP), BOOTLOADER_COMMAND_TIMESTAMP) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_TIMESTAMP);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_TIMESTAMP)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_TIMESTAMP)) == '='){

				string arg = cmd.substr(strlen(BOOTLOADER_COMMAND_TIMESTAMP)+1);
				time_t timestamp = 0;
				timestamp = atoi(arg.c_str());
				set_time(timestamp);

				// nastavit timestamp
				BOOTLOADER_COMMANDS_INFO("%u\n", (unsigned int)timestamp);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_TIMESTAMP)){

			// precist timestamp
			time_t timestamp = 0;
			time(&timestamp);
			BOOTLOADER_COMMANDS_INFO("%u\n", (unsigned int)timestamp);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * BACKUPTIME
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUPTIME), BOOTLOADER_COMMAND_BACKUPTIME) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_BACKUPTIME);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_BACKUPTIME)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_BACKUPTIME)) == '='){

				tmp32 = atoi(cmd.substr(strlen(BOOTLOADER_COMMAND_BACKUPTIME)+1).c_str());
				config->backuptime = tmp32;
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				BOOTLOADER_COMMANDS_INFO("%d\n", config->backuptime);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_BACKUPTIME)){

			BOOTLOADER_COMMANDS_INFO("%u\n", (unsigned int)config->backuptime);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * WEBVIEW
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_WEBVIEW), BOOTLOADER_COMMAND_WEBVIEW) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_WEBVIEW);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_WEBVIEW)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_WEBVIEW)) == '='){

				tmp32 = atoi(cmd.substr(strlen(BOOTLOADER_COMMAND_WEBVIEW)+1).c_str());
				config->webview = tmp32;
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				BOOTLOADER_COMMANDS_INFO("%d\n", config->webview);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_WEBVIEW)){

			BOOTLOADER_COMMANDS_INFO("%u\n", (unsigned int)config->webview);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * WEBPORT
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_WEBPORT), BOOTLOADER_COMMAND_WEBPORT) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_WEBPORT);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_WEBPORT)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_WEBPORT)) == '='){

				tmp32 = atoi(cmd.substr(strlen(BOOTLOADER_COMMAND_WEBPORT)+1).c_str());
				config->webport = tmp32;
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				BOOTLOADER_COMMANDS_INFO("%d\n", config->webport);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_WEBPORT)){

			BOOTLOADER_COMMANDS_INFO("%u\n", (unsigned int)config->webport);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * TIMEOFFSET
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_TIMEOFFSET), BOOTLOADER_COMMAND_TIMEOFFSET) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_TIMEOFFSET);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_TIMEOFFSET)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_TIMEOFFSET)) == '='){

				tmp32 = atoi(cmd.substr(strlen(BOOTLOADER_COMMAND_TIMEOFFSET)+1).c_str());
				config->timeoffset = tmp32;
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				BOOTLOADER_COMMANDS_INFO("%d\n", config->timeoffset);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_TIMEOFFSET)){

			BOOTLOADER_COMMANDS_INFO("%u\n", (unsigned int)config->timeoffset);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * TIMESYNC
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_TIMESYNC), BOOTLOADER_COMMAND_TIMESYNC) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_TIMESYNC);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_TIMESYNC)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_TIMESYNC)) == '='){

				tmp32 = atoi(cmd.substr(strlen(BOOTLOADER_COMMAND_TIMESYNC)+1).c_str());
				config->timesync = tmp32;
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				BOOTLOADER_COMMANDS_INFO("%d\n", config->timesync);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_TIMESYNC)){

			BOOTLOADER_COMMANDS_INFO("%u\n", (unsigned int)config->timesync);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * LOWPANBR
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_LOWPANBR), BOOTLOADER_COMMAND_LOWPANBR) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_LOWPANBR);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_LOWPANBR)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_LOWPANBR)) == '='){

				tmp32 = atoi(cmd.substr(strlen(BOOTLOADER_COMMAND_LOWPANBR)+1).c_str());
				config->lowpanbr = tmp32;
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				BOOTLOADER_COMMANDS_INFO("%d\n", config->lowpanbr);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_LOWPANBR)){

			BOOTLOADER_COMMANDS_INFO("%u\n", (unsigned int)config->lowpanbr);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * RESTARTBL
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_RESTARTBL), BOOTLOADER_COMMAND_RESTARTBL) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_RESTARTBL);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_RESTARTBL)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_RESTARTBL)) == '='){

				tmp32 = atoi(cmd.substr(strlen(BOOTLOADER_COMMAND_RESTARTBL)+1).c_str());
				config->restartbl = tmp32;
				extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, config, sizeof(struct_config_yoda));

				BOOTLOADER_COMMANDS_INFO("%d\n", config->lowpanbr);

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_RESTARTBL)){

			BOOTLOADER_COMMANDS_INFO("%u\n", (unsigned int)config->restartbl);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * REVISION
	 */
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_REVISION), BOOTLOADER_COMMAND_REVISION) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_REVISION);

		// dostatecna delka pro set
		if(cmd.size()>strlen(BOOTLOADER_COMMAND_REVISION)+1){

			// obsahuje rovnitko
			if(cmd.at(strlen(BOOTLOADER_COMMAND_REVISION)) == '='){

				tmp32 = get_revision();

				// not set yet
				if(tmp32!=0xFFFFFFFF){

					BOOTLOADER_COMMANDS_INFO("revision already set: %08X\n", get_revision());

				} else {

					tmp32 = strtoul(cmd.substr(strlen(BOOTLOADER_COMMAND_REVISION)+1).c_str(), NULL, 16);

					// save it litte endian
					uint8_t tmp8 = 0;
					tmp8 = (tmp32>> 0)&0xFF;
					OTP::write(1, 0, tmp8);
					tmp8 = (tmp32>> 8)&0xFF;
					OTP::write(1, 1, tmp8);
					tmp8 = (tmp32>>16)&0xFF;
					OTP::write(1, 2, tmp8);
					tmp8 = (tmp32>>24)&0xFF;
					OTP::write(1, 3, tmp8);

					// read back from OTP
					tmp32 = get_revision();
					BOOTLOADER_COMMANDS_INFO("%08X\n", (unsigned int)tmp32);

				}

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// presna delka pro get
		} else if(cmd.size()==strlen(BOOTLOADER_COMMAND_REVISION)){

			tmp32 = get_revision();

			BOOTLOADER_COMMANDS_INFO("%08X\n", (unsigned int)tmp32);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}

	/*
	 * WIFIBRIDGE
	 */
#if defined(TARGET_BYZANCE_YODAG2)
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_WIFIBRIDGE), BOOTLOADER_COMMAND_WIFIBRIDGE) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_WIFIBRIDGE);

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

				BOOTLOADER_COMMANDS_INFO("%d\n", tmp32);

				/*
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
				*/

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}
#endif

	/*
	 * WIFIPROGRAM
	 */
#if defined(TARGET_BYZANCE_YODAG2)
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_WIFIPROGRAM), BOOTLOADER_COMMAND_WIFIPROGRAM) == 0){

		BOOTLOADER_COMMANDS_INFO("%s=", BOOTLOADER_COMMAND_WIFIPROGRAM);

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
				BOOTLOADER_COMMANDS_INFO("%d\n", tmp32);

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

				/*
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
				*/

			} else {
				BOOTLOADER_COMMANDS_INFO("error\n");
			}

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			BOOTLOADER_COMMANDS_INFO("error\n");
		}
#endif

	/*
	 * WIFIAP
	 */
#if defined(TARGET_BYZANCE_YODAG2)
	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_WIFIAP), BOOTLOADER_COMMAND_WIFIAP) == 0){

		BOOTLOADER_COMMANDS_INFO("%s", BOOTLOADER_COMMAND_WIFIAP);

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
#endif

	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_UPLOAD_START), BOOTLOADER_COMMAND_UPLOAD_START) == 0){

		BOOTLOADER_COMMANDS_INFO("%s", BOOTLOADER_COMMAND_UPLOAD_START);

	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_UPLOAD_DATA), BOOTLOADER_COMMAND_UPLOAD_DATA) == 0){

		BOOTLOADER_COMMANDS_INFO("%s", BOOTLOADER_COMMAND_UPLOAD_DATA);

	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_UPLOAD_END), BOOTLOADER_COMMAND_UPLOAD_END) == 0){

		BOOTLOADER_COMMANDS_INFO("%s", BOOTLOADER_COMMAND_UPLOAD_END);

	} else if(cmd.compare(0, strlen(BOOTLOADER_COMMAND_UPDATE), BOOTLOADER_COMMAND_UPDATE) == 0){

		BOOTLOADER_COMMANDS_INFO("%s", BOOTLOADER_COMMAND_UPDATE);

	/*
	 * UNSUPPORTED COMMAND
	 */
	} else {

		BOOTLOADER_COMMANDS_INFO("%s=error\n", cmd.c_str());
	}

	return BOOTLOADER_COMMAND_OK;
  
}

void show_mqtt_connection(struct_mqtt *mqtt, const char* prefix){
	BOOTLOADER_COMMANDS_INFO("%s=host:\t%s\n", prefix, mqtt->hostname);
	BOOTLOADER_COMMANDS_INFO("%s=port:\t%d\n", prefix, mqtt->port);
	BOOTLOADER_COMMANDS_INFO("%s=user:\t%s\n", prefix, mqtt->username);
	BOOTLOADER_COMMANDS_INFO("%s=pass:\t%s\n", prefix, mqtt->password);
}

#endif /* TARGETS DEFINED */
