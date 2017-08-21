#include "Configurator.h"

ExtMem*			Configurator::_extmem;

struct_config_yoda		Configurator::_config;

int Configurator::init(ExtMem* extmem){

	int rc = 0;

	_extmem	= extmem;

	// load structs
	rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &_config, sizeof(struct_config_yoda));
	if(rc){
		CONFIGURATOR_ERROR("byzance: init: Extmem read error, catastrophic failure (code=%d)\n", rc);
		return CONFIG_ERROR_MEMORY;
	}

	rc = set_defaults();
	if(rc>0){
		CONFIGURATOR_WARNING("config: init: some component set to default\n");
	} else if (rc<0){
		CONFIGURATOR_ERROR("config: init: some component set to default error\n");
	}

	// show structs

	return 0;
}

int Configurator::set_defaults(bool forced){

	int rc		= 0;
	int ret		= 0;

	return ret;
}

int Configurator::get_flashflag(uint32_t* val){

	*val = _config.flashflag;

	return CONFIG_OK;

}

int Configurator::get_autobackup(uint32_t* val){

	*val = _config.autobackup;

	return CONFIG_OK;
}

int Configurator::get_wdenable(uint32_t* val){

	*val = _config.wdenable;

	return CONFIG_OK;
}

int Configurator::get_wdtime(uint32_t* val){

	*val = _config.wdtime;

	return CONFIG_OK;
}

int Configurator::get_blreport(uint32_t* val){

	*val = _config.blreport;

	return CONFIG_OK;
}

int Configurator::get_netsource(uint32_t* val){

	*val = _config.netsource;

	return CONFIG_OK;
}

int Configurator::get_configured(uint32_t* val){

	*val = _config.configured;

	return CONFIG_OK;
}

int Configurator::get_launched(uint32_t* val){

	*val = _config.launched;

	return CONFIG_OK;
}

int Configurator::get_alias(char* val){

	strcpy(val, _config.alias);

	return CONFIG_OK;
}

int Configurator::get_trusted(uint32_t* val){

	*val = _config.trusted;

	return CONFIG_OK;
}

int Configurator::get_backuptime(uint32_t* val){

	*val = _config.backuptime;

	return CONFIG_OK;
}

int Configurator::get_webview(uint32_t* val){

	*val = _config.webview;

	return CONFIG_OK;
}

int Configurator::get_webport(uint32_t* val){

	*val = _config.webport;

	return CONFIG_OK;
}

int Configurator::get_timeoffset(uint32_t* val){

	*val = _config.timeoffset;

	return CONFIG_OK;
}

int Configurator::get_timesync(uint32_t* val){

	*val = _config.timesync;

	return CONFIG_OK;
}

int Configurator::get_lowpanbr(uint32_t* val){

	*val = _config.lowpanbr;

	return CONFIG_OK;
}

int Configurator::get_restartbl(uint32_t* val){

	*val = _config.restartbl;

	return CONFIG_OK;
}

int Configurator::set_flashflag(uint32_t val, bool save){

	int rc = 0;

	// parameter has changed
	if(val!=_config.flashflag){

		_config.flashflag = val;

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				return CONFIG_ERROR_MEMORY;
			}
		}
	}

	return CONFIG_OK;
}

int Configurator::set_autobackup(uint32_t val, bool save){

	int rc = 0;

	// parameter has changed
	if(val!=_config.autobackup){

		_config.autobackup = val;

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				return CONFIG_ERROR_MEMORY;
			}
		}
	}

	return CONFIG_OK;
}

int Configurator::set_wdenable(uint32_t val, bool save){

	int rc = 0;

	// parameter has changed
	if(val!=_config.wdenable){

		_config.wdenable = val;

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				return CONFIG_ERROR_MEMORY;
			}
		}
	}

	return CONFIG_OK;
}

int Configurator::set_wdtime(uint32_t val, bool save){

	int rc = 0;

	// parameter has changed
	if(val!=_config.wdtime){

		_config.wdtime = val;

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				return CONFIG_ERROR_MEMORY;
			}
		}
	}

	return CONFIG_OK;
}

int Configurator::set_blreport(uint32_t val, bool save){

	int rc = 0;

	// parameter has changed
	if(val!=_config.blreport){

		_config.blreport = val;

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				return CONFIG_ERROR_MEMORY;
			}
		}
	}

	return CONFIG_OK;
}

int Configurator::set_netsource(uint32_t val, bool save){

	int rc = 0;

	// parameter has changed
	if(val!=_config.netsource){

		_config.netsource = val;

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				return CONFIG_ERROR_MEMORY;
			}
		}
	}

	return CONFIG_OK;
}

int Configurator::set_configured(uint32_t val, bool save){

	int rc = 0;

	// parameter has changed
	if(val!=_config.configured){

		_config.configured = val;

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				return CONFIG_ERROR_MEMORY;
			}
		}
	}

	return CONFIG_OK;
}

int Configurator::set_launched(uint32_t val, bool save){

	int rc = 0;

	// parameter has changed
	if(val!=_config.launched){

		_config.launched = val;

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				return CONFIG_ERROR_MEMORY;
			}
		}
	}

	return CONFIG_OK;
}

int Configurator::set_alias(char* val, bool save){

	int rc = 0;

	// parameter has changed
	if(strcmp(val, _config.alias)!=0){

		strcpy(_config.alias, val);

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				return CONFIG_ERROR_MEMORY;
			}
		}
	}

	return CONFIG_OK;
}

int Configurator::set_trusted(uint32_t val, bool save){

	int rc = 0;

	// parameter has changed
	if(val!=_config.trusted){

		_config.trusted = val;

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				return CONFIG_ERROR_MEMORY;
			}
		}
	}

	return CONFIG_OK;
}

int Configurator::set_backuptime(uint32_t val, bool save){

	int rc = 0;

	// parameter has changed
	if(val!=_config.backuptime){

		_config.backuptime = val;

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				return CONFIG_ERROR_MEMORY;
			}
		}
	}

	return CONFIG_OK;
}

int Configurator::set_webview(uint32_t val, bool save){

	int rc = 0;

	// parameter has changed
	if(val!=_config.webview){

		_config.webview = val;

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				return CONFIG_ERROR_MEMORY;
			}
		}
	}

	return CONFIG_OK;
}

int Configurator::set_webport(uint32_t val, bool save){

	int rc = 0;

	// parameter has changed
	if(val!=_config.webport){

		_config.webport = val;

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				return CONFIG_ERROR_MEMORY;
			}
		}
	}

	return CONFIG_OK;
}

int Configurator::set_timeoffset(uint32_t val, bool save){

	int rc = 0;

	// parameter has changed
	if(val!=_config.timeoffset){

		_config.timeoffset = val;

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				return CONFIG_ERROR_MEMORY;
			}
		}
	}

	return CONFIG_OK;
}

int Configurator::set_timesync(uint32_t val, bool save){

	int rc = 0;

	// parameter has changed
	if(val!=_config.timesync){

		_config.timesync = val;

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				return CONFIG_ERROR_MEMORY;
			}
		}
	}

	return CONFIG_OK;
}

int Configurator::set_lowpanbr(uint32_t val, bool save){

	int rc = 0;

	// parameter has changed
	if(val!=_config.lowpanbr){

		_config.lowpanbr = val;

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				return CONFIG_ERROR_MEMORY;
			}
		}
	}

	return CONFIG_OK;
}

int Configurator::set_restartbl(uint32_t val, bool save){

	int rc = 0;

	// parameter has changed
	if(val!=_config.restartbl){

		_config.restartbl = val;

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				return CONFIG_ERROR_MEMORY;
			}
		}
	}

	return CONFIG_OK;
}

int Configurator::_save_config(){

	int rc = 0;

	rc = _extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &_config, sizeof(struct_config_yoda));
	CONFIGURATOR_DEBUG("config: _save_config: config struct has been saved\n");

	return rc;

}
