/*
 * TLC59116.cpp
 *
 *  Created on: 18. 10. 2017
 *      Author: Viktor
 */

#include "TLC59116.h"



TLC59116::TLC59116(void){
	_addr = TLC59116_DEFAULT_ADDRESS;
	_i2c = NULL;

	TLC59116_TRACE("TLC59116 Constructor: _addr: 0x%02X (%d)\n", _addr, _addr);
}



uint32_t TLC59116::initialize(PinName sda, PinName scl) {
	_i2c = new I2C(sda, scl);
	_i2c->frequency(400000);

	TLC59116_TRACE("TLC59116 Init: _addr: 0x%02X (%d)\n", _addr, _addr);

	return 0;
}


uint32_t TLC59116::led_on(uint32_t param){
	int rc = 0;
	char reg[42];


	TLC59116_TRACE("TLC59116::led_on..\n");

	reg[0] = 0b10000000;	// Control Register
	reg[1] = 0b1111;		// MODE1 Register
	reg[2] = 0b10100000;	// MODE2 Register

	for(uint8_t i = 0; i < 16; i++){
		reg[3 + i] = 0xf0;		// PWMx Register
	}

	reg[3 + 16 + 0] = 0x10;	// GRPPWM
	reg[3 + 16 + 1] = 0x01; // GRPFREQ

	reg[3 + 16 + 2 + 0] = 0b11111111;	// LED driver x is individual brightness can be controlled through its PWMx register.
	reg[3 + 16 + 2 + 1] = 0b11111111;	// LED driver x is individual brightness can be controlled through its PWMx register.
	reg[3 + 16 + 2 + 2] = 0b11111111;	// LED driver x is individual brightness can be controlled through its PWMx register.
	reg[3 + 16 + 2 + 3] = 0b11111111;	// LED driver x is individual brightness can be controlled through its PWMx register.


	TLC59116_TRACE("_addr: 0x%02X (%d)\n", _addr, _addr);

	// rc 0 on success, otherwise failure
	rc = _i2c->write(_addr, (const char*)reg, 3 + 16 + 2 + 4, 1);
	if(rc){
		TLC59116_ERROR("TLC59116: _write_bytes: write failed (%d)\n", rc);
		return 1;
	}
	TLC59116_ERROR("TLC59116: write 1 ok\n");

	TLC59116_TRACE("=== writed data ===\n");
	for(uint8_t i = 0; i < 23; i++){
		TLC59116_TRACE("reg[%02d] = 0x%02X, ", i, reg[i]);

		if((i % 4) == 3){
			TLC59116_TRACE("\n");
		}
	}
	TLC59116_TRACE("\n\n");
	Thread::wait(100);



	////////////////////// read it //////////////////////
	for(uint8_t i = 0; i < 23; i++){
		reg[0] = 0x00;
	}
	// rc 0 on success, otherwise failure
	rc = _i2c->read(_addr, (char*)reg, 23);
	if(rc){
		TLC59116_TRACE("TCA6424: _read_bytes: read failed\n");
		return 0;
	}

	TLC59116_TRACE("=== read out data ===\n");
	for(uint8_t i = 0; i < 23; i++){
		TLC59116_TRACE("reg[%02d] = 0x%02X, ", i, reg[i]);

		if((i % 4) == 3){
			TLC59116_TRACE("\n");
		}
	}
	TLC59116_TRACE("\n\n");



	/*Thread::wait(5);
	reg[0] = 0x09;
	reg[1] = 0b1111;

	// rc 0 on success, otherwise failure
	rc = _i2c->write(_addr, (const char*)reg, 2, 0);
	if(rc){
		TLC59116_ERROR("TLC59116: _write_bytes: write failed (%d)\n", rc);
		return 2;
	}

	TLC59116_ERROR("TLC59116: write 2 ok");

	return 0;*/
}
