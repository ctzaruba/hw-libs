#include "LedModule.h"

DigitalOut		*LedModule::_led_red;
DigitalOut		*LedModule::_led_grn;
DigitalOut 		*LedModule::_led_blu;

LedModuleCore	*LedModule::_led_core_red;
LedModuleCore	*LedModule::_led_core_grn;
LedModuleCore	*LedModule::_led_core_blu;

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
	_led_grn = new DigitalOut(LED_GREEN, 1);
	_led_blu = new DigitalOut(LED_BLUE, 1);

	// Invertovana logika LED vystupu
	_led_core_red = new LedModuleCore(_led_red, true);	// red
	_led_core_grn = new LedModuleCore(_led_grn, true); // green
	_led_core_blu = new LedModuleCore(_led_blu, true); // blue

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

	// disable all leds (inverted logic)
	*_led_red = true;
	*_led_grn = true;
	*_led_blu = true;

	LEDMODULE_TRACE("ledmodule: stop returning %d\n", rc);

	return rc;
}

/**
 * Nastavuje stav dane LED podle predaneho blikaciho kodu.
 * Funkce se hodi pro pouziti na verzi HW GEN3 s RGB LED.
 *
 * @param uint8_t color - 3b dlouhy barevny kod, viz *.h soubor k teto funkci
 * @param uint32_t sequence - 32b dlouhy binarni kod blikaciho kodu
 */
bool LedModule::set(uint8_t color, uint32_t sequence){

	bool rc = 0;

	if(!_instance_exist){
		rc = init();
	}

	if(!_enabled) return 0;

	_led_core_red->set(((color & 0b100) >> 2) ? sequence : 0);
	_led_core_grn->set(((color & 0b010) >> 1) ? sequence : 0);
	_led_core_blu->set(((color & 0b001) >> 0) ? sequence : 0);

	return rc;
}

void LedModule::run(void) {

	bool rc = 0;

	if(!_enabled) return;

	_led_core_red->run();
	_led_core_grn->run();
	_led_core_blu->run();

}














