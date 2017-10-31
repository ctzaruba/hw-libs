/*
 * LedModuleCore.cpp
 *
 *  Created on: 20. 9. 2016
 *      Author: Viktor
 */

#include "LedModuleCore.h"

#include "ByzanceLogger.h"

/**
 * , bool led_inverted - set 1 iff logic low turns the LED on, else set 0
 */
LedModuleCore::LedModuleCore(DigitalOut * led_core, uint32_t sequence, bool led_inverted){

	_sequence = sequence;
	_bit_cntr = 0;

	_highest_bit = LED_MODULE_SIZE;
	_pin = led_core;
	_led_inverted = led_inverted;
}


void LedModuleCore::run(void){

	// Rozsvitim podle aktualniho bitu
	if(_led_inverted){
		*_pin = (_sequence & (1 << _bit_cntr)) == 0 ? 1 : 0;
	}else{
		*_pin = (_sequence & (1 << _bit_cntr)) == 0 ? 0 : 1;
	}

	// decrement or reset counter
	if(_bit_cntr > 0){
		_bit_cntr--;
	} else {
		_bit_cntr = _highest_bit;
	}
}


void LedModuleCore::set(uint32_t sequence){

	if(_sequence == sequence){
		return;
	}

	// find highest bit of sequence
    uint8_t highest_bit = 0;
    for (uint8_t var = 0; var < LED_MODULE_SIZE; var++){
        if ((sequence & (1 << var)) != 0){
            highest_bit = var;
        }
    }

    // update variables
    _sequence = sequence;
    _bit_cntr = highest_bit;
    _highest_bit = highest_bit;
}
