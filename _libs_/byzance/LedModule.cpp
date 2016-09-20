#include "LedModule.h"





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














