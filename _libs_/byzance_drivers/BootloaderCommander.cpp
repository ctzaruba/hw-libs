#include "BootloaderCommander.h"

size_t BootloaderCommander::_cmdcount;

BootloaderCommander::BootloaderCommander(void){

	// https://stackoverflow.com/questions/1898657/result-of-sizeof-on-array-of-structs-in-c
	_cmdcount = sizeof commands / sizeof commands[0];
}

size_t BootloaderCommander::size(void){
	return _cmdcount;
};

int BootloaderCommander::get(uint8_t index, char* cmd){

	// if size is e.g. 10, indexes are numbered 0-9
	// which means for size 10 there is index 10+ invalid
	if(index>=_cmdcount){
		return -1;
	}

	strcpy(cmd, commands[index].name);

	return true;

};

int	BootloaderCommander::parse(string& cmd){

	size_t pos;

	for(uint32_t i = 0; i<_cmdcount; i++){
		pos = cmd.find_first_of(commands[i].name);
		if(pos==0){
			commands[i].fp(COMMAND_TYPE_WITHOUT, NULL);

		}
	}

}

int BootloaderCommander::cmd_help(cmd_type_t type, const char* arg){

	for(uint32_t i = 0; i<_cmdcount; i++){
		COMMANDER_INFO("%s (%s)\n", commands[i].name, type_to_str(commands[i].type));
	}

}

int BootloaderCommander::cmd_overview(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_restart(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_target(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_fullid(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_hash(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_trusted(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_launch_reset(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_defaults(cmd_type_t type, const char* arg){

}


int BootloaderCommander::cmd_devlist_clear(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_devlist_counter(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_devlist_list(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_normal_mqtt_hostname(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_normal_mqtt_port(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_normal_mqtt_username(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_normal_mqtt_password(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_backup_mqtt_hostname(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_backup_mqtt_port(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_backup_mqtt_username(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_backup_mqtt_password(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_wifi_ssid(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_wifi_pass(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_alias(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_mac(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_blreport(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_wdenable(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_wdtime(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_autobackup(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_netsource(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_configured(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_timestamp(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_backuptime(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_webview(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_webport(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_timeoffset(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_timesync(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_lowpanbr(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_restartbl(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_revision(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_info(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_memsize(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_format(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_firmware(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_upload_start(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_upload_data(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_upload_end(cmd_type_t type, const char* arg){

}

int BootloaderCommander::cmd_update(cmd_type_t type, const char* arg){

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
