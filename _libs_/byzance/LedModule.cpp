#include "LedModule.h"

/**
 * Pouziti:
 *
 * main.cpp:
 *
 * #include "mbed.h"
 * #include "LedModule.h"
 *
 * // Led diody definovany v souboru "LedModule.h" v prislusnem enumu
 * void main(uint8_t args){
 *		LedModule::set(LED_ID_RED, 1);	// Rozsvit LED red a nech ji svitit
 *		Thread::wait(1000);
 *
 *		LedModule::set(LED_ID_RED, 0b10100000);	// RED dvakrat blikne, pauza a znovu
 *		Thread::wait(1000);
 *
 *		LedModule::set(LED_ID_RED, 0);	// Zhasni LED red a nech ji vypnutou
 *		Thread::wait(1000);
 *
 * 		while(1){
 * 			LedModule::run();
 * 			Thread::wait(10);
 * 		}
 * }
 *
 */


DigitalOut		*LedModule::_led_red;
DigitalOut		*LedModule::_led_green;
DigitalOut 		*LedModule::_led_sys;
LedModuleCore	*LedModule::_led_core_red;
LedModuleCore	*LedModule::_led_core_green;
LedModuleCore	*LedModule::_led_core_sys;

Ticker			*LedModule::_led_ticker;

bool			LedModule::_instance_exist;

void LedModule::init(){

	if (_instance_exist == true){
		return;
	}
	_led_red = new DigitalOut(LED_RED, 0);
	_led_green = new DigitalOut(LED_GREEN, 0);
	_led_sys = new DigitalOut(LED_SYS, 0);

	_led_core_red = new LedModuleCore(_led_red, 0);
	_led_core_green = new LedModuleCore(_led_green, 0);
	_led_core_sys = new LedModuleCore(_led_sys, 0);

	*_led_red = 1;
	*_led_green = 1;
	*_led_sys = 1;
	Thread::wait(200);
	*_led_red = 0;
	*_led_green = 0;
	*_led_sys = 0;

	_led_ticker = new Ticker();

}

void LedModule::start(uint32_t ms){
	_led_ticker->attach(&run, (float)((float)ms/1000.0));
}

void LedModule::stop(){
	_led_ticker->detach();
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

uint32_t LedModule::get(led_id_enum led){
	switch(led){
		case led_id_enum::LED_ID_RED:
			_led_core_red->get();
			break;
		case led_id_enum::LED_ID_GREEN:
			_led_core_green->get();
			break;
		case led_id_enum::LED_ID_SYS:
			_led_core_sys->get();
			break;
	}

	return 0;
}


/**
 * Nastaveuje rychlost blikani. Cim nizsi cislo, tim rychleji (min. 0).
 */
/*
void LedModule::set_speed(uint16_t speed){
	_led_core_red->set_speed(speed);
	_led_core_green->set_speed(speed);
	_led_core_sys->set_speed(speed);
}

void LedModule::set_speed(led_id_enum led, uint16_t speed){
	switch(led){
		case led_id_enum::LED_ID_RED:
			_led_core_red->set_speed(speed);
			break;
		case led_id_enum::LED_ID_GREEN:
			_led_core_green->set_speed(speed);
			break;
		case led_id_enum::LED_ID_SYS:
			_led_core_sys->set_speed(speed);
			break;
	}
}

uint16_t LedModule::get_speed(led_id_enum led){
	switch(led){
		case led_id_enum::LED_ID_RED:
			return _led_core_red->get_speed();
			break;
		case led_id_enum::LED_ID_GREEN:
			return _led_core_green->get_speed();
			break;
		case led_id_enum::LED_ID_SYS:
			return _led_core_sys->get_speed();
			break;
	}
	return 0;
}
*/

void LedModule::run(void) {
	_led_core_red->run();
	_led_core_green->run();
	_led_core_sys->run();
}














