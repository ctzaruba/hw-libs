#include "Configurator.h"

ExtMem*			Configurator::_extmem;

int Configurator::init(ExtMem* extmem){

	int rc = 0;

	_extmem	= extmem;

  // load structs

	//rc = set_defaults();
	if(rc>0){
		CONFIGURATOR_WARNING("configurator: init: some component set to default\n");
	} else if (rc<0){
		CONFIGURATOR_ERROR("configurator: init: some component set to default error\n");
	}

  // show structs

	return 0;
}
