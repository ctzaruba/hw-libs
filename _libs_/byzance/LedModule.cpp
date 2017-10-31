#include "LedModule.h"

DigitalOut		*LedModule::_led_red;
DigitalOut		*LedModule::_led_green;
DigitalOut 		*LedModule::_led_sys;
LedModuleCore	*LedModule::_led_core_red;
LedModuleCore	*LedModule::_led_core_green;
LedModuleCore	*LedModule::_led_core_sys;

Ticker			*LedModule::_led_ticker = NULL;

bool			LedModule::_enabled;
bool			LedModule::_instance_exist;

/*
 * @return true		- inited right now
 * @return false	- inited earlier
 */
bool LedModule::init(){

	// return true after first init
	// otherwise don't init again and return false
	if (_instance_exist){
		LEDMODULE_TRACE("ledmodule: init skipped\n");
		return false;
	}

	LEDMODULE_TRACE("ledmodule: init follows\n");

	_led_red = new DigitalOut(LED_RED, 1);
	_led_green = new DigitalOut(LED_GREEN, 1);
	_led_sys = new DigitalOut(LED_BLUE, 1);

	// Invertovana logika LED vystupu
	_led_core_red = new LedModuleCore(_led_red, 0, true);	// red
	_led_core_green = new LedModuleCore(_led_green, 0, true); // green
	_led_core_sys = new LedModuleCore(_led_sys, 0, true); // blue

	_led_ticker = new Ticker();

	_instance_exist = true;

	return true;
}

/*
 * @return true		- inited for the first time
 * @return false	- inited earlier
 */
bool LedModule::start(uint32_t ms){

	bool rc = 0;

	if(!_instance_exist){
		rc = init();
	}

	_enabled = true;

	if(_led_ticker!=NULL){
		_led_ticker->attach(&run, (float)((float)ms/1000.0));
	}

	LEDMODULE_TRACE("ledmodule: start returning %d\n", rc);

	return rc;
}

/*
 * @return true		- inited for the first time
 * @return false	- inited earlier
 */
bool LedModule::stop(){

	bool rc = 0;

	if(!_instance_exist){
		rc = init();
	}

	_enabled = false;

	if(_led_ticker!=NULL){
		_led_ticker->detach();
	}

	LEDMODULE_TRACE("ledmodule: stop returning %d\n", rc);

	return rc;
}


/**
 * Nastavuje stav dane LED podle predaneho blikaciho kodu.
 * Funkce se hodi pro pouziti na verzi HW GEN2.0 a GEN2.1 s oddelenymi LED (green, red, sys)
 *
 * @param led_id_enum led - identifikator LED, se kterou se pracuje
 * @param uint32_t state - 32b dlouhy binarni kod blikaciho kodu
 */
/*
void LedModule::set(led_id_enum led, uint32_t state){

	if(!_enabled) return;

	switch(led){
		case led_id_enum::LED_ID_RED:
			_led_core_red->set(state);
			break;
		case led_id_enum::LED_ID_GREEN:
			_led_core_green->set(state);
			break;
		case led_id_enum::LED_ID_SYS:
			_led_core_sys->set(state);
			break;
	}
}
*/

/**
 * Nastavuje stav dane LED podle predaneho blikaciho kodu.
 * Funkce se hodi pro pouziti na verzi HW GEN3 s RGB LED.
 *
 * @param led_id_enum led - identifikator LED, se kterou se pracuje
 * @param uint8_t color - 3b dlouhy barevny kod, viz *.h soubor k teto funkci
 * @param uint32_t state - 32b dlouhy binarni kod blikaciho kodu
 */
void LedModule::set(led_id_enum led, uint8_t color, uint32_t state){

	if(!_enabled) return;

	switch(led){
		case led_id_enum::LED_ID_RGB:

			_led_core_red->set(((color & 0b100) >> 2) ? state : 0);
			_led_core_green->set(((color & 0b010) >> 1) ? state : 0);
			_led_core_sys->set(((color & 0b001) >> 0) ? state : 0);
			break;
	}
}

void LedModule::run(void) {

	if(!_enabled) return;

	_led_core_red->run();
	_led_core_green->run();
	_led_core_sys->run();
}














