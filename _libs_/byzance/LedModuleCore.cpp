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
LedModuleCore::LedModuleCore(DigitalOut * led_core, uint32_t state, bool led_inverted){
	_state = state;
	_delay = false;
	_bit_cntr = 0;
	_delay_cntr = 0;
	_speed = LED_MODULE_SPEED;
	_speed_cntr = 0;
	_highest_bit = LED_MODULE_SIZE;
	_led_core = led_core;
	_led_inverted = led_inverted;
}


void LedModuleCore::run(void){
	// ByzanceLogger::log("LED: led_core==NULL - %d\n", _led_core == NULL ? 1 : 0);
	// Reseni celkove rychlosti modulu.
	if(_speed_cntr < _speed){
		_speed_cntr++;
		return;
	}
	_speed_cntr = 0;


	// Jestlize mam udelat pauzu mezi kody, bude LED zhasnuta
	if (_delay_cntr > 0){
		_delay_cntr--;
		*_led_core = 0;
		return;
	}

	// Rozsvitim podle aktualniho bitu
	// ByzanceLogger::log("LED: value = %d\n", (_state & (1 << _bit_cntr)) == 0 ? 0 : 1);
	if(_led_inverted){
		*_led_core = (_state & (1 << _bit_cntr)) == 0 ? 1 : 0;
	}else{
		*_led_core = (_state & (1 << _bit_cntr)) == 0 ? 0 : 1;
	}
	_bit_cntr--;

	// Zkontroluji, jestli uz nejsem na poslednim bitu.
	if(_bit_cntr == -1){
		_bit_cntr = _highest_bit;

		// Vyzaduje se po me pauza mezi kody?
		_delay == true ? _delay_cntr = LED_MODULE_SIZE/3 : _delay_cntr = 0;
	}
}


void LedModuleCore::set(uint32_t state, bool delay){
	//ByzanceLogger::log("%d == %d:  %d\n", _state, state, _state == state);
	if((_state == state) && (_delay == delay)){
		return;
	}

    uint8_t highest_bit = 0;
    for (uint8_t var = 0; var < LED_MODULE_SIZE; var++){
        if ((state & (1 << var)) != 0){
            highest_bit = var;
        }
    }
    // ByzanceLogger::log("set_state: highest_bit=%d, delay=%d, state=%d\n", highest_bit, delay, state);

    _state = state;
    _delay = delay;
    _bit_cntr = highest_bit;
    _highest_bit = highest_bit;
}

uint32_t LedModuleCore::get(void){
	return _state;
}

/*
void LedModuleCore::set_speed(uint16_t speed){
	_speed_cntr = 0;
	_speed = speed;
}

uint16_t LedModuleCore::get_speed(void){
	return _speed;
}
*/


