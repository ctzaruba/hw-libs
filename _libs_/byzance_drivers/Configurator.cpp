#include "Configurator.h"

ExtMem*					Configurator::_extmem;

struct_config_ioda		Configurator::_config;
bool 					Configurator::_initialised = false;

Callback<void(void)>	Configurator::_param_changed;

CONFIGURATOR_MUTEX_DEFINITION_C;

// TODO: add bootloader - interface bootloader_print
REGISTER_DEBUG(Configurator);

int Configurator::init(ExtMem* extmem){

	int rc = 0;

	_extmem	= extmem;

	// load structs
	rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &_config, sizeof(struct_config_ioda));
	if(rc){
		__ERROR("extmem read error (code=%d)\n", rc);
		return CONFIG_ERROR_MEMORY;
	}

	rc = set_defaults();
	if(rc>0){
		__WARNING("some component set to default\n");
	} else if (rc<0){
		__ERROR("some component set to default error\n");
	}

	// show structs
	_initialised=true;
	return 0;
}

int Configurator::set_defaults(bool forced){

	int rc		= 0;
	bool erase	= 0;
	bool correct	= 0;

	// check if field should be set to default
	if(!forced){

		if(struct_is_empty(&_config, sizeof(struct_config_ioda))){
			erase = 1;
		} else {

			/*
			 * NOW CHECK AND EVENTUALLY CORRECT VALUES
			 */
			if(_config.flashflag==0xFFFFFFFF){
				_config.flashflag = DEFAULTS_CONF_FLASHFLAG;
				correct = 1;
			}

			if(_config.autobackup==0xFFFFFFFF){
				_config.autobackup = DEFAULTS_CONF_AUTOBACKUP;
				correct = 1;
			}

			if(_config.wdenable==0xFFFFFFFF){
				_config.wdenable = DEFAULTS_CONF_WATCHDOG_ENABLED;
				correct = 1;
			}

			if(_config.wdtime==0xFFFFFFFF){
				_config.wdtime = DEFAULTS_CONF_WATCHDOG_TIME;
				correct = 1;
			}

			if(_config.blreport==0xFFFFFFFF){
				_config.blreport = DEFAULTS_CONF_BOOTLOADER_REPORT;
				correct = 1;
			}

			if(_config.netsource==0xFFFFFFFF){
				_config.netsource = DEFAULTS_CONF_NETSOURCE;
				correct = 1;
			}

			if(_config.configured==0xFFFFFFFF){
				_config.configured = DEFAULTS_CONF_CONFIGURED;
				correct = 1;
			}

			if(_config.launched==0xFFFFFFFF){
				_config.launched = DEFAULTS_CONF_LAUNCHED;
				correct = 1;
			}

			// alias must be composed of printable characters and must contain at least one termination byte
			uint8_t count_print = 0;
			uint8_t count_null	= 0;

			for(uint32_t i = 0; i<sizeof(_config.alias); i++){

				// is printable ascii character?
				if(isprint(_config.alias[i])){
					count_print++;

				// is termination byte?
				} else if(_config.alias[i]==0x00){
					count_null++;
					break;
				} else {
					break;
				}
			}

			if(!(count_print>0)||!(count_null>0)){
				correct = 1;
			}

			if(_config.reconnect==0xFFFFFFFF){
				_config.reconnect = DEFAULTS_CONF_RECONNECT;
				correct = 1;
			}

			if(_config.encryption==0xFFFFFFFF){
				_config.encryption = DEFAULTS_CONF_ENCRYPTION;
				correct = 1;
			}

			if(_config.webview==0xFFFFFFFF){
				_config.webview = DEFAULTS_CONF_WEBVIEW;
				correct = 1;
			}

			if(_config.webport==0xFFFFFFFF){
				_config.webport = DEFAULTS_CONF_WEBPORT;
				correct = 1;
			}

			if(_config.timeoffset==0xFFFFFFFF){
				_config.timeoffset = DEFAULTS_CONF_TIMEOFFSET;
				correct = 1;
			}

			if(_config.timesync==0xFFFFFFFF){
				_config.timesync = DEFAULTS_CONF_TIMESYNC;
				correct = 1;
			}

			if(_config.lowpanbr==0xFFFFFFFF){
				_config.lowpanbr = DEFAULTS_CONF_LOWPANBR;
				correct = 1;
			}

			if(_config.restartbl==0xFFFFFFFF){
				_config.restartbl = DEFAULTS_CONF_RESTARTBL;
				correct = 1;
			}

			if(_config.autojump==0xFFFFFFFF){
				_config.autojump = DEFAULTS_CONF_AUTOJUMP;
				correct = 1;
			}

			if(_config.lastpart==0xFFFFFFFF){
				_config.lastpart = DEFAULTS_CONF_LASTPART;
				correct = 1;
			}

			if(_config.restored==0xFFFFFFFF){
				_config.restored = DEFAULTS_CONF_RESTORED;
				correct = 1;
			}
		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			_defaults_struct_config_ioda(&_config);
			__DEBUG("set_defaults: set\n");
		}

		//rc = _save_config();
		// automatically saves config (first parameter = true)
		/*
		rc = set_confighash(true, CONFIGURATOR_DEFAULT_TIMEOUT);
		if(rc){
			return -1;
		}
		*/

		rc = _save_config();
		if(rc){
			CONFIGURATOR_MUTEX_UNLOCK;
			__ERROR("configurator save failed\n");
			return CONFIG_ERROR_MEMORY;
		}

		// notify about change
		if(_param_changed){
			_param_changed.call();
		}

		return 1;
	}

	return 0;
}

int Configurator::get_flashflag(uint32_t* val, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	*val = _config.flashflag;

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;

}

int Configurator::get_autobackup(uint32_t* val, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	*val = _config.autobackup;

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::get_wdenable(uint32_t* val, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	*val = _config.wdenable;

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::get_wdtime(uint32_t* val, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	*val = _config.wdtime;

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::get_blreport(uint32_t* val, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	*val = _config.blreport;

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::get_netsource(uint32_t* val, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	*val = _config.netsource;

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::get_configured(uint32_t* val, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	*val = _config.configured;

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::get_launched(uint32_t* val, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	*val = _config.launched;

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::get_alias(char* val, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	strcpy(val, _config.alias);

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::get_reconnect(uint32_t* val, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	*val = _config.reconnect;

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::get_encryption(uint32_t* val, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	*val = _config.encryption;

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::get_webview(uint32_t* val, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	*val = _config.webview;

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::get_webport(uint32_t* val, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	*val = _config.webport;

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::get_timeoffset(int* val, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	*val = _config.timeoffset;

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::get_timesync(uint32_t* val, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	*val = _config.timesync;

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::get_lowpanbr(uint32_t* val, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	*val = _config.lowpanbr;

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::get_restartbl(uint32_t* val, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	*val = _config.restartbl;

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::get_autojump(uint32_t* val, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	*val = _config.autojump;

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::get_lastpart(uint32_t* val, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	*val = _config.lastpart;

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::get_restored(uint32_t* val, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	*val = _config.restored;

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::set_flashflag(uint32_t val, bool save, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(val!=_config.flashflag){

		__DEBUG("updating flashflag from %u to %u\n", _config.flashflag, val);

		_config.flashflag = val;

		// no confighash

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				CONFIGURATOR_MUTEX_UNLOCK;
				return CONFIG_ERROR_MEMORY;
			}
		}

		// notify about change
		if(_param_changed){
			_param_changed.call();
		}
	}

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::set_autobackup(uint32_t val, bool save, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(val!=_config.autobackup){

		__DEBUG("updating autobackup from %u to %u\n", _config.autobackup, val);

		_config.autobackup = val;

		/*
		// save is performed inside confighash function
		rc = set_confighash(save, ms);
		if(rc){
			CONFIGURATOR_MUTEX_UNLOCK;
			return CONFIG_ERROR_MEMORY;
		}
		*/
		// save it
		if(save){
			rc = _save_config();
			if(rc){
				CONFIGURATOR_MUTEX_UNLOCK;
				__ERROR("configurator save failed\n");
				return CONFIG_ERROR_MEMORY;
			}
		}

		// notify about change
		if(_param_changed){
			_param_changed.call();
		}
	}

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::set_wdenable(uint32_t val, bool save, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(val!=_config.wdenable){

		__DEBUG("updating wdenable from %u to %u\n", _config.wdenable, val);

		_config.wdenable = val;

		/*
		// save is performed inside confighash function
		rc = set_confighash(save, ms);
		if(rc){
			CONFIGURATOR_MUTEX_UNLOCK;
			return CONFIG_ERROR_MEMORY;
		}
		*/
		// save it
		if(save){
			rc = _save_config();
			if(rc){
				CONFIGURATOR_MUTEX_UNLOCK;
				__ERROR("configurator save failed\n");
				return CONFIG_ERROR_MEMORY;
			}
		}

		// notify about change
		if(_param_changed){
			_param_changed.call();
		}
	}

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::set_wdtime(uint32_t val, bool save, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(val!=_config.wdtime){

		__DEBUG("updating wdtime from %u to %u\n", _config.wdtime, val);

		_config.wdtime = val;

		/*
		// save is performed inside confighash function
		rc = set_confighash(save, ms);
		if(rc){
			CONFIGURATOR_MUTEX_UNLOCK;
			return CONFIG_ERROR_MEMORY;
		}
		*/
		// save it
		if(save){
			rc = _save_config();
			if(rc){
				CONFIGURATOR_MUTEX_UNLOCK;
				__ERROR("configurator save failed\n");
				return CONFIG_ERROR_MEMORY;
			}
		}

		// notify about change
		if(_param_changed){
			_param_changed.call();
		}
	}

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::set_blreport(uint32_t val, bool save, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(val!=_config.blreport){

		__DEBUG("updating blreport from %u to %u\n", _config.blreport, val);

		_config.blreport = val;

		/*
		// save is performed inside confighash function
		rc = set_confighash(save, ms);
		if(rc){
			CONFIGURATOR_MUTEX_UNLOCK;
			return CONFIG_ERROR_MEMORY;
		}
		*/

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				CONFIGURATOR_MUTEX_UNLOCK;
				__ERROR("configurator save failed\n");
				return CONFIG_ERROR_MEMORY;
			}
		}

		// notify about change
		if(_param_changed){
			_param_changed.call();
		}
	}

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::set_netsource(uint32_t val, bool save, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(val!=_config.netsource){

		__DEBUG("updating netsource from %u to %u\n", _config.netsource, val);

		_config.netsource = val;

		/*
		// save is performed inside confighash function
		rc = set_confighash(save, ms);
		if(rc){
			CONFIGURATOR_MUTEX_UNLOCK;
			return CONFIG_ERROR_MEMORY;
		}
		*/
		// save it
		if(save){
			rc = _save_config();
			if(rc){
				CONFIGURATOR_MUTEX_UNLOCK;
				__ERROR("configurator save failed\n");
				return CONFIG_ERROR_MEMORY;
			}
		}

		// notify about change
		if(_param_changed){
			_param_changed.call();
		}
	}

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::set_configured(uint32_t val, bool save, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(val!=_config.configured){

		__DEBUG("updating configured from %u to %u\n", _config.configured, val);

		_config.configured = val;

		/*
		// save is performed inside confighash function
		rc = set_confighash(save, ms);
		if(rc){
			CONFIGURATOR_MUTEX_UNLOCK;
			return CONFIG_ERROR_MEMORY;
		}
		*/

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				CONFIGURATOR_MUTEX_UNLOCK;
				__ERROR("configurator save failed\n");
				return CONFIG_ERROR_MEMORY;
			}
		}

		// notify about change
		if(_param_changed){
			_param_changed.call();
		}
	}

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::set_launched(uint32_t val, bool save, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(val!=_config.launched){

		__DEBUG("updating launched from %u to %u\n", _config.launched, val);

		_config.launched = val;

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				CONFIGURATOR_MUTEX_UNLOCK;
				return CONFIG_ERROR_MEMORY;
			}
		}

		// notify about change
		if(_param_changed){
			_param_changed.call();
		}
	}

	// no confighash

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::set_alias(const char* val, bool save, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(strcmp(val, _config.alias)!=0){

		__DEBUG("updating alias from %u to %u\n", _config.alias, val);

		strcpy(_config.alias, val);

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				CONFIGURATOR_MUTEX_UNLOCK;
				__ERROR("configurator save failed\n");
				return CONFIG_ERROR_MEMORY;
			}
		}

		// notify about change
		if(_param_changed){
			_param_changed.call();
		}
	}

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::set_reconnect(uint32_t val, bool save, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(val!=_config.reconnect){

		__DEBUG("updating reconnect from %u to %u\n", _config.reconnect, val);

		_config.reconnect = val;

		/*
		// save is performed inside confighash function
		rc = set_confighash(save, ms);
		if(rc){
			CONFIGURATOR_MUTEX_UNLOCK;
			return CONFIG_ERROR_MEMORY;
		}
		*/
		// save it
		if(save){
			rc = _save_config();
			if(rc){
				CONFIGURATOR_MUTEX_UNLOCK;
				__ERROR("configurator save failed\n");
				return CONFIG_ERROR_MEMORY;
			}
		}

		// notify about change
		if(_param_changed){
			_param_changed.call();
		}
	}

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::set_encryption(uint32_t val, bool save, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(val!=_config.encryption){

		__DEBUG("updating encryption from %u to %u\n", _config.encryption, val);

		_config.encryption = val;

		/*
		// save is performed inside confighash function
		rc = set_confighash(save, ms);
		if(rc){
			CONFIGURATOR_MUTEX_UNLOCK;
			return CONFIG_ERROR_MEMORY;
		}
		*/
		// save it
		if(save){
			rc = _save_config();
			if(rc){
				CONFIGURATOR_MUTEX_UNLOCK;
				__ERROR("configurator save failed\n");
				return CONFIG_ERROR_MEMORY;
			}
		}

		// notify about change
		if(_param_changed){
			_param_changed.call();
		}
	}

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::set_webview(uint32_t val, bool save, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(val!=_config.webview){

		__DEBUG("updating webview from %u to %u\n", _config.webview, val);

		_config.webview = val;

		/*
		// save is performed inside confighash function
		rc = set_confighash(save, ms);
		if(rc){
			CONFIGURATOR_MUTEX_UNLOCK;
			return CONFIG_ERROR_MEMORY;
		}
		*/
		// save it
		if(save){
			rc = _save_config();
			if(rc){
				CONFIGURATOR_MUTEX_UNLOCK;
				__ERROR("configurator save failed\n");
				return CONFIG_ERROR_MEMORY;
			}
		}

		// notify about change
		if(_param_changed){
			_param_changed.call();
		}
	}

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::set_webport(uint32_t val, bool save, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(val!=_config.webport){

		__DEBUG("updating webport from %u to %u\n", _config.webport, val);

		_config.webport = val;

		/*
		// save is performed inside confighash function
		rc = set_confighash(save, ms);
		if(rc){
			CONFIGURATOR_MUTEX_UNLOCK;
			return CONFIG_ERROR_MEMORY;
		}
		*/
		// save it
		if(save){
			rc = _save_config();
			if(rc){
				CONFIGURATOR_MUTEX_UNLOCK;
				__ERROR("configurator save failed\n");
				return CONFIG_ERROR_MEMORY;
			}
		}

		// notify about change
		if(_param_changed){
			_param_changed.call();
		}
	}

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::set_timeoffset(int val, bool save, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(val!=_config.timeoffset){

		__DEBUG("updating timeoffset from %u to %u\n", _config.timeoffset, val);

		_config.timeoffset = val;

		/*
		// save is performed inside confighash function
		rc = set_confighash(save, ms);
		if(rc){
			CONFIGURATOR_MUTEX_UNLOCK;
			return CONFIG_ERROR_MEMORY;
		}
		*/
		// save it
		if(save){
			rc = _save_config();
			if(rc){
				CONFIGURATOR_MUTEX_UNLOCK;
				__ERROR("configurator save failed\n");
				return CONFIG_ERROR_MEMORY;
			}
		}

		// notify about change
		if(_param_changed){
			_param_changed.call();
		}
	}

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::set_timesync(uint32_t val, bool save, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(val!=_config.timesync){

		__DEBUG("updating timesync from %u to %u\n", _config.timesync, val);

		_config.timesync = val;

		/*
		// save is performed inside confighash function
		rc = set_confighash(save, ms);
		if(rc){
			CONFIGURATOR_MUTEX_UNLOCK;
			return CONFIG_ERROR_MEMORY;
		}
		*/

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				CONFIGURATOR_MUTEX_UNLOCK;
				__ERROR("configurator save failed\n");
				return CONFIG_ERROR_MEMORY;
			}
		}

		// notify about change
		if(_param_changed){
			_param_changed.call();
		}
	}

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::set_lowpanbr(uint32_t val, bool save, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(val!=_config.lowpanbr){

		__DEBUG("updating lowpanbr from %u to %u\n", _config.lowpanbr, val);

		_config.lowpanbr = val;

		/*
		// save is performed inside confighash function
		rc = set_confighash(save, ms);
		if(rc){
			CONFIGURATOR_MUTEX_UNLOCK;
			return CONFIG_ERROR_MEMORY;
		}
		*/

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				CONFIGURATOR_MUTEX_UNLOCK;
				__ERROR("configurator save failed\n");
				return CONFIG_ERROR_MEMORY;
			}
		}

		// notify about change
		if(_param_changed){
			_param_changed.call();
		}
	}

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::set_restartbl(uint32_t val, bool save, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(val!=_config.restartbl){

		__DEBUG("updating restartbl from %u to %u\n", _config.restartbl, val);

		_config.restartbl = val;

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				CONFIGURATOR_MUTEX_UNLOCK;
				return CONFIG_ERROR_MEMORY;
			}
		}

		// notify about change
		if(_param_changed){
			_param_changed.call();
		}
	}

	// no confighash

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::set_autojump(uint32_t val, bool save, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(val!=_config.autojump){

		__DEBUG("updating autojump from %u to %u\n", _config.autojump, val);

		_config.autojump = val;

		/*
		// save is performed inside confighash function
		rc = set_confighash(save, ms);
		if(rc){
			CONFIGURATOR_MUTEX_UNLOCK;
			return CONFIG_ERROR_MEMORY;
		}
		*/

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				CONFIGURATOR_MUTEX_UNLOCK;
				__ERROR("configurator save failed\n");
				return CONFIG_ERROR_MEMORY;
			}
		}

		// notify about change
		if(_param_changed){
			_param_changed.call();
		}
	}

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::set_lastpart(uint32_t val, bool save, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(val!=_config.lastpart){

		__DEBUG("updating lastpart from %u to %u\n", _config.lastpart, val);

		_config.lastpart = val;

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				CONFIGURATOR_MUTEX_UNLOCK;
				return CONFIG_ERROR_MEMORY;
			}
		}

		// notify about change
		if(_param_changed){
			_param_changed.call();
		}
	}

	// no confighash

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

#ifdef NECHCI
int Configurator::set_confighash(bool save, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	int rc = 0;

	/*
	// overflow caused by incrementation
	if(_config.confighash==0xFFFFFFFF){
		_config.confighash = DEFAULTS_CONF_CONFIGHASH;

	// normal incrementation
	} else {
		_config.confighash++;
	}

	__DEBUG("confighash is now %u\n", _config.confighash);
	*/

	// save it
	if(save){
		rc = _save_config();
		if(rc){
			CONFIGURATOR_MUTEX_UNLOCK;
			return CONFIG_ERROR_MEMORY;
		}
	}

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}
#endif

int Configurator::set_restored(uint32_t val, bool save, uint32_t ms){

	CONFIGURATOR_UNUSED_MS;

	CONFIGURATOR_INIT_CHECK;

	CONFIGURATOR_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(val!=_config.restored){

		_config.restored = val;

		// save it
		if(save){
			rc = _save_config();
			if(rc){
				CONFIGURATOR_MUTEX_UNLOCK;
				return CONFIG_ERROR_MEMORY;
			}
		}

		// notify about change
		if(_param_changed){
			_param_changed.call();
		}
	}

	CONFIGURATOR_MUTEX_UNLOCK;
	return CONFIG_OK;
}

int Configurator::_save_config(){

	int rc = 0;

	rc = _extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &_config, sizeof(struct_config_ioda));
	if(rc){
		__ERROR("config struct save failed\n");
	}

	__DEBUG("config struct has been saved\n");

	return 0;

}

void Configurator::_defaults_struct_config_ioda(struct_config_ioda *conf){
	conf->flashflag 			= DEFAULTS_CONF_FLASHFLAG;
	conf->autobackup			= DEFAULTS_CONF_AUTOBACKUP;
	conf->wdenable				= DEFAULTS_CONF_WATCHDOG_ENABLED;
	conf->wdtime				= DEFAULTS_CONF_WATCHDOG_TIME;
	conf->blreport				= DEFAULTS_CONF_BOOTLOADER_REPORT;
	conf->netsource				= DEFAULTS_CONF_NETSOURCE;
	conf->configured			= DEFAULTS_CONF_CONFIGURED;
	conf->launched				= DEFAULTS_CONF_LAUNCHED;
	strcpy(conf->alias, 		  DEFAULTS_CONF_ALIAS);
	conf->reconnect				= DEFAULTS_CONF_RECONNECT;
	conf->encryption			= DEFAULTS_CONF_ENCRYPTION;
	conf->webview				= DEFAULTS_CONF_WEBVIEW;
	conf->webport				= DEFAULTS_CONF_WEBPORT;
	conf->timeoffset			= DEFAULTS_CONF_TIMEOFFSET;
	conf->timesync				= DEFAULTS_CONF_TIMESYNC;
	conf->lowpanbr				= DEFAULTS_CONF_LOWPANBR;
	conf->restartbl				= DEFAULTS_CONF_RESTARTBL;
	conf->autojump				= DEFAULTS_CONF_AUTOJUMP;
	conf->lastpart				= DEFAULTS_CONF_LASTPART;
	//conf->confighash			= DEFAULTS_CONF_CONFIGHASH;
	conf->restored				= DEFAULTS_CONF_RESTORED;
}

void Configurator::attach_param_changed(void (*function)(void)) {
	__TRACE("attaching param changed callback\n");
	_param_changed = callback(function);
}
