#include "Confighash.h"

ExtMem*			Confighash::_extmem;

uint32_t		Confighash::_confighash;

REGISTER_DEBUG(Confighash);

int Confighash::init(ExtMem* extmem){

	int rc = 0;

	_extmem	= extmem;

	rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_CONFIGHASH, &_confighash, sizeof(uint32_t));
	if(rc){
		__ERROR("confighash read error\n");
		return -1;
	}

	__DEBUG("confighash has been read\n");
	
	return 0;

}

int Confighash::update_confighash(){
	int rc = 0;

	// overflow caused by incrementation
	if(_confighash==0xFFFFFFFF){
		_confighash = DEFAULTS_CONFIGHASH;

	// normal incrementation
	} else {
		_confighash++;
	}

	rc = _extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_CONFIGHASH, &_confighash, sizeof(uint32_t));
	if(rc){
		__ERROR("confighash write failed\n");
	}

	__DEBUG("confighash saved; value = %d\n", _confighash);

	return 0;
}

int Confighash::get_confighash(uint32_t* val){

	*val = _confighash;

	return 0;

}
