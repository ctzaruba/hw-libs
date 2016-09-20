#include "LedModule.h"










LedModuleCore::LedModuleCore(DigitalOut * led_core, uint32_t state){
	_state = state;
	_delay = false;
	_bit_cntr = 0;
	_delay_cntr = 0;
	_speed = LED_MODULE_SPEED;
	_speed_cntr = 0;
	_highest_bit = LED_MODULE_SIZE;
	_led_core = led_core;
}


void LedModuleCore::run(void){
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
	//ByzanceLogger::log("LED: value = %d\n", (_state & (1 << _bit_cntr)) == 0 ? 0 : 1);
	*_led_core = (_state & (1 << _bit_cntr)) == 0 ? 0 : 1;
	_bit_cntr--;

	// Zkontroluji, jestli uz nejsem na poslednim bitu.
	if(_bit_cntr == -1){
		_bit_cntr = _highest_bit;

		// Vyzaduje se po me pauza mezi kody?
		_delay == true ? _delay_cntr = LED_MODULE_SIZE/3 : _delay_cntr = 0;
	}
}


void LedModuleCore::set(uint32_t state, bool delay){
    uint8_t highest_bit = 0;
    for (uint8_t var = 0; var < LED_MODULE_SIZE; var++){
        if ((state & (1 << var)) != 0){
            highest_bit = var;
        }
    }
    //ByzanceLogger::log("set_state: highest_bit=%d, delay=%d, state=%d\n", highest_bit, delay, state);

    _state = state;
    _delay = delay;
    _bit_cntr = highest_bit;
    _highest_bit = highest_bit;
}





DigitalOut		*LedModule::_led_red;
DigitalOut		*LedModule::_led_green;
DigitalOut 		*LedModule::_led_sys;
LedModuleCore	*LedModule::_led_core_red;
LedModuleCore	*LedModule::_led_core_green;
LedModuleCore	*LedModule::_led_core_sys;

bool			LedModule::_instance_exist;


void LedModule::init(void){
	if (_instance_exist == true){
		return;
	}
	_led_red = new DigitalOut(LED_RED, 0);
	_led_green = new DigitalOut(LED_GREEN, 0);
	_led_sys = new DigitalOut(LED_SYS, 0);

	_led_core_red = new LedModuleCore(_led_red, 0);
	_led_core_green = new LedModuleCore(_led_green, 0);
	_led_core_sys = new LedModuleCore(_led_sys, 0);

	*_led_red = 1; *_led_green = 1; *_led_sys = 1;	 wait_ms(200);
	*_led_red = 0; *_led_green = 0; *_led_sys = 0;
}


void LedModule::set(led_id_enum led, uint32_t state, bool delay){
	switch(led){
		case led_id_enum::LED_ID_RED:
			_led_core_red->set(state, delay);
			break;
		case led_id_enum::LED_ID_GREEN:
			_led_core_green->set(state, delay);
			break;
		case led_id_enum::LED_ID_SYS:
			_led_core_sys->set(state, delay);
			break;
	}
}


void LedModule::run(void) {
	_led_core_red->run();
	_led_core_green->run();
	_led_core_sys->run();
}














