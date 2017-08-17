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
