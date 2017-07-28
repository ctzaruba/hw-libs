#include "BootloaderCommander.h"

size_t				BootloaderCommander::_cmdcount;
struct_config_yoda*	BootloaderCommander::_config;

BootloaderCommander::BootloaderCommander(){

	// https://stackoverflow.com/questions/1898657/result-of-sizeof-on-array-of-structs-in-c
	_cmdcount = sizeof commands / sizeof commands[0];
}

void BootloaderCommander::init(ExtMem *extmem, IntMem *intmem, struct_config_yoda *config){
	_extmem = extmem;
	_intmem = intmem;
	_config = config;
}

size_t BootloaderCommander::size(void){
	return _cmdcount;
};

/*
int BootloaderCommander::get(uint8_t index, char* cmd){

	// if size is e.g. 10, indexes are numbered 0-9
	// which means for size 10 there is index 10+ invalid
	if(index>=_cmdcount){
		return -1;
	}

	strcpy(cmd, commands[index].name);

	return true;

};
*/

int	BootloaderCommander::parse(string& cmd){

	char response[128];
	size_t pos;
	size_t poseq;
	cmd_type_t req_type;
	const char* arg;

	/*
	 * Command looks like
	 * mac
	 * mac=argument
	 *
	 * if there is command followed by equal sign, command has argument after equal sign
	 * otherwise is it command without argument
	 *
	 * iff e.g. command lenght=3 and equal sign position is 3 (indexed from 0); its okay
	 */

	COMMANDER_INFO("rcvd command = %s\n", cmd.c_str());

	for(uint32_t i = 0; i<_cmdcount; i++){

		COMMANDER_INFO("matching name = %s, cmd = %s\n", commands[i].name, cmd.c_str());

		pos = cmd.find(commands[i].name);

		COMMANDER_INFO("pos=%d\n", pos);

		// command match
		if(pos==0){

			COMMANDER_INFO("matched cmd = %s, strlen=%d\n", commands[i].name, strlen(commands[i].name));

			poseq = cmd.find("=");
			COMMANDER_INFO("poseq=%d\n", poseq);

			/*
			 * PARAMETER DETECTION
			 */
			// command is followed by equal sing (probably PARAM type)
			if(strlen(commands[i].name)==poseq){
				arg = cmd.c_str() + poseq + 1;
				COMMANDER_INFO("type param, arg=%s\n", arg);
				req_type=COMMAND_TYPE_PARAM;
			// not followed by equal sign (probably WITHOUT param type)
			} else {
				COMMANDER_INFO("type without\n", arg);
				req_type=COMMAND_TYPE_WITHOUT;
			}

			/*
			 * VERIFICATION AND CALLING
			 */
			// requesting command without parameter
			if(req_type==COMMAND_TYPE_WITHOUT){

				// command supports variant without parameter
				if((commands[i].type==COMMAND_TYPE_WITHOUT)||(commands[i].type==COMMAND_TYPE_BOTH)){
					COMMANDER_INFO("calling without\n");
					commands[i].fp(COMMAND_TYPE_WITHOUT, NULL, response);

				// not supported, probably because command needs parameter
				} else {
					COMMANDER_INFO("param missing\n");
					break;
				}

			// requesting command WITH parameter
			} else if (req_type==COMMAND_TYPE_PARAM){

				// command supports variant with parameter
				if((commands[i].type==COMMAND_TYPE_PARAM)||(commands[i].type==COMMAND_TYPE_BOTH)){
					COMMANDER_INFO("calling with param\n");
					commands[i].fp(COMMAND_TYPE_PARAM, arg, response);

				// not supported, because command is only possible without argument
				} else {
					COMMANDER_INFO("param redundant\n");
					break;
				}

			}

			COMMANDER_INFO("response=%s", response);

			return 0;
		} else {
			COMMANDER_INFO("not matched, continue\n");
		}
	}

}

int BootloaderCommander::cmd_help(cmd_type_t type, const char* arg, char* resp){

	for(uint32_t i = 0; i<_cmdcount; i++){
		COMMANDER_INFO("%s (%s)\n", commands[i].name, type_to_str(commands[i].type));
	}

}

int BootloaderCommander::cmd_overview(cmd_type_t type, const char* arg, char* resp){

	// TODO: curently writes help instead of overview
	for(uint32_t i = 0; i<_cmdcount; i++){
		COMMANDER_INFO("%s (%s)\n", commands[i].name, type_to_str(commands[i].type));
	}
}

int BootloaderCommander::cmd_restart(cmd_type_t type, const char* arg, char* resp){

	wait_ms(100);
	HAL_NVIC_SystemReset();

}

int BootloaderCommander::cmd_target(cmd_type_t type, const char* arg, char* resp){

	//BOOTLOADER_COMMANDS_INFO("%s\n", TOSTRING(__BUILD_TARGET__));

}

int BootloaderCommander::cmd_fullid(cmd_type_t type, const char* arg, char* resp){

	/*
	// fullid
	char full_id[32];
	get_fullid(full_id);
	BOOTLOADER_COMMANDS_INFO("%s=%s\n", BOOTLOADER_COMMAND_FULLID, full_id);
	*/

}

int BootloaderCommander::cmd_hash(cmd_type_t type, const char* arg, char* resp){

}

int BootloaderCommander::cmd_trusted(cmd_type_t type, const char* arg, char* resp){

}

int BootloaderCommander::cmd_launch_reset(cmd_type_t type, const char* arg, char* resp){

}

int BootloaderCommander::cmd_defaults(cmd_type_t type, const char* arg, char* resp){

}


int BootloaderCommander::cmd_devlist_clear(cmd_type_t type, const char* arg, char* resp){

}

int BootloaderCommander::cmd_devlist_counter(cmd_type_t type, const char* arg, char* resp){

}

int BootloaderCommander::cmd_devlist_list(cmd_type_t type, const char* arg, char* resp){

}

int BootloaderCommander::cmd_normal_mqtt_hostname(cmd_type_t type, const char* arg, char* resp){

	struct_mqtt tmp_mqtt;
	_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){

	}
}

int BootloaderCommander::cmd_normal_mqtt_port(cmd_type_t type, const char* arg, char* resp){

	struct_mqtt tmp_mqtt;
	_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){

	}
}

int BootloaderCommander::cmd_normal_mqtt_username(cmd_type_t type, const char* arg, char* resp){

	struct_mqtt tmp_mqtt;
	_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){

	}
}

int BootloaderCommander::cmd_normal_mqtt_password(cmd_type_t type, const char* arg, char* resp){

	struct_mqtt tmp_mqtt;
	_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){

	}
}

int BootloaderCommander::cmd_backup_mqtt_hostname(cmd_type_t type, const char* arg, char* resp){

	struct_mqtt tmp_mqtt;
	_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){

	}
}

int BootloaderCommander::cmd_backup_mqtt_port(cmd_type_t type, const char* arg, char* resp){

	struct_mqtt tmp_mqtt;
	_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){

	}
}

int BootloaderCommander::cmd_backup_mqtt_username(cmd_type_t type, const char* arg, char* resp){

	struct_mqtt tmp_mqtt;
	_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){

	}
}

int BootloaderCommander::cmd_backup_mqtt_password(cmd_type_t type, const char* arg, char* resp){

	struct_mqtt tmp_mqtt;
	_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){

	}
}

int BootloaderCommander::cmd_wifi_ssid(cmd_type_t type, const char* arg, char* resp){

	struct_wifi_credentials tmp_credentials;
	_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){

	}
}

int BootloaderCommander::cmd_wifi_pass(cmd_type_t type, const char* arg, char* resp){

	struct_wifi_credentials tmp_credentials;
	_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){

	}
}

int BootloaderCommander::cmd_alias(cmd_type_t type, const char* arg, char* resp){

	uint32_t tmp32 = 0;

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){
		strcpy(_config->alias, arg);
		_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, _config, sizeof(struct_config_yoda));
	}
}

int BootloaderCommander::cmd_mac(cmd_type_t type, const char* arg, char* resp){

	uint32_t tmp32 = 0;

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){

	}
}

int BootloaderCommander::cmd_blreport(cmd_type_t type, const char* arg, char* resp){

	uint32_t tmp32 = 0;

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){
		tmp32 = atoi(arg);
		_config->bootloader_report = tmp32;
		_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, _config, sizeof(struct_config_yoda));
	}
}

int BootloaderCommander::cmd_wdenable(cmd_type_t type, const char* arg, char* resp){

	uint32_t tmp32 = 0;

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){
		tmp32 = atoi(arg);
		_config->wd_enabled = tmp32;
		_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, _config, sizeof(struct_config_yoda));
	}
}

int BootloaderCommander::cmd_wdtime(cmd_type_t type, const char* arg, char* resp){

	uint32_t tmp32 = 0;

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){
		tmp32 = atoi(arg);
		_config->wd_time = tmp32;
		_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, _config, sizeof(struct_config_yoda));
	}
}

int BootloaderCommander::cmd_autobackup(cmd_type_t type, const char* arg, char* resp){

	uint32_t tmp32 = 0;

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){
		tmp32 = atoi(arg);
		_config->autobackup = tmp32;
		_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, _config, sizeof(struct_config_yoda));
	}
}

int BootloaderCommander::cmd_netsource(cmd_type_t type, const char* arg, char* resp){

	uint32_t tmp32 = 0;

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){
		tmp32 = atoi(arg);
		_config->netsource = tmp32;
		_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, _config, sizeof(struct_config_yoda));
	}
}

int BootloaderCommander::cmd_configured(cmd_type_t type, const char* arg, char* resp){

	uint32_t tmp32 = 0;

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){
		tmp32 = atoi(arg);
		_config->configured = tmp32;
		_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, _config, sizeof(struct_config_yoda));
	}
}

int BootloaderCommander::cmd_timestamp(cmd_type_t type, const char* arg, char* resp){

	uint32_t tmp32 = 0;

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){

		time_t timestamp = 0;
		timestamp = atoi(arg);
		set_time(timestamp);
	}
}

int BootloaderCommander::cmd_backuptime(cmd_type_t type, const char* arg, char* resp){

	uint32_t tmp32 = 0;

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){
		tmp32 = atoi(arg);
		_config->backuptime = tmp32;
		_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, _config, sizeof(struct_config_yoda));
	}
}

int BootloaderCommander::cmd_webview(cmd_type_t type, const char* arg, char* resp){

	uint32_t tmp32 = 0;

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){
		tmp32 = atoi(arg);
		_config->webview = tmp32;
		_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, _config, sizeof(struct_config_yoda));
	}
}

int BootloaderCommander::cmd_webport(cmd_type_t type, const char* arg, char* resp){

	uint32_t tmp32 = 0;

	// read
	if(type == COMMAND_TYPE_WITHOUT){
		tmp32 = atoi(arg);
		_config->webport = tmp32;
		_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, _config, sizeof(struct_config_yoda));
	// write
	} else if (type == COMMAND_TYPE_PARAM){

	}
}

int BootloaderCommander::cmd_timeoffset(cmd_type_t type, const char* arg, char* resp){

	uint32_t tmp32 = 0;

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){
		tmp32 = atoi(arg);
		_config->timeoffset = tmp32;
		_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, _config, sizeof(struct_config_yoda));
	}
}

int BootloaderCommander::cmd_timesync(cmd_type_t type, const char* arg, char* resp){

	uint32_t tmp32 = 0;

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){
		tmp32 = atoi(arg);
		_config->timesync = tmp32;
		_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, _config, sizeof(struct_config_yoda));
	}
}

int BootloaderCommander::cmd_lowpanbr(cmd_type_t type, const char* arg, char* resp){

	uint32_t tmp32 = 0;

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){

		tmp32 = atoi(arg);
		_config->lowpanbr = tmp32;
		_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, _config, sizeof(struct_config_yoda));

	}
}

int BootloaderCommander::cmd_restartbl(cmd_type_t type, const char* arg, char* resp){

	uint32_t tmp32 = 0;

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){

		tmp32 = atoi(arg);
		_config->restartbl = tmp32;
		_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, _config, sizeof(struct_config_yoda));
	}

}

int BootloaderCommander::cmd_revision(cmd_type_t type, const char* arg, char* resp){

	// read
	if(type == COMMAND_TYPE_WITHOUT){

	// write
	} else if (type == COMMAND_TYPE_PARAM){

	}

}

int BootloaderCommander::cmd_info(cmd_type_t type, const char* arg, char* resp){


}

int BootloaderCommander::cmd_memsize(cmd_type_t type, const char* arg, char* resp){

}

int BootloaderCommander::cmd_format(cmd_type_t type, const char* arg, char* resp){

}

int BootloaderCommander::cmd_firmware(cmd_type_t type, const char* arg, char* resp){

}

int BootloaderCommander::cmd_upload_start(cmd_type_t type, const char* arg, char* resp){

}

int BootloaderCommander::cmd_upload_data(cmd_type_t type, const char* arg, char* resp){

}

int BootloaderCommander::cmd_upload_end(cmd_type_t type, const char* arg, char* resp){

}

int BootloaderCommander::cmd_update(cmd_type_t type, const char* arg, char* resp){

}

const char* BootloaderCommander::type_to_str(cmd_type_t type){

	if(type==COMMAND_TYPE_WITHOUT){
		return "-";
	} else if (type == COMMAND_TYPE_PARAM){
		return "=";
	} else if (type == COMMAND_TYPE_BOTH){
		return "-/=";
	}

	return "";
}
