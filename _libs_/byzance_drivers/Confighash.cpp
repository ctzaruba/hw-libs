#include "Confighash.h"

ExtMem*			Confighash::_extmem;

uint32_t		Confighash::_confighash;

REGISTER_DEBUG(Confighash);

int Confighash::init(ExtMem* extmem){

	int rc = 0;

	_extmem	= extmem;

	
}

int Confighash::update_confighash(){
	int rc = 0;

	rc = _extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_CONFIGHASH, &_confighash, sizeof(uint32_t));
	__DEBUG("_save_config: config struct has been saved\n");

	return rc;
}
