#include "LedModule.h"

DigitalOut*		LedModule::_led_red;
DigitalOut*		LedModule::_led_grn;
DigitalOut*		LedModule::_led_blu;

uint8_t			LedModule::_color;
uint32_t		LedModule::_sequence;
int8_t			LedModule::_bit_cntr;
int8_t			LedModule::_highest_bit;

bool 			LedModule::_led_inverted;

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

	_led_ticker = new Ticker();

	_color = LED_COLOR_BLACK;
	_sequence = 0;
	_bit_cntr = 0;
	_highest_bit = 0;

	_led_inverted = 1;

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

	if(!_enabled){
		//LEDMODULE_TRACE("ledmodule: set: not enabled\n");
		return 0;
	}

	// there is no change -> return
	if((_color==color)&&(_sequence == sequence)){
		//LEDMODULE_TRACE("ledmodule: unchanged; color=0x%08X, sequence=0x%08X, highest_bit=%d\n", _color, _sequence, _highest_bit);
		return 0;
	}

	// find highest bit of sequence
    for (uint8_t var = 0; var < sizeof(sequence)*8; var++){
        if ((sequence & (1 << var)) != 0){
            _highest_bit = var;
        }
    }

    // update variables
	_color = color;
    _sequence = sequence;
    _bit_cntr = _highest_bit;

    LEDMODULE_TRACE("ledmodule: updated; color=0x%08X, sequence=0x%08X, highest_bit=%d\n", _color, _sequence, _highest_bit);

	return rc;
}

void LedModule::run(void) {

	if(!_enabled) return;

	bool bit;
	bool val_r;
	bool val_g;
	bool val_b;

	// read next bit from sequence
	bit = _sequence & (1 << _bit_cntr);

	// new red color
	if((_color & 0b100)&&(bit)){
		val_r = 1;
	} else {
		val_r = 0;
	}

	// new green color
	if((_color & 0b010)&&(bit)){
		val_g = 1;
	} else {
		val_g = 0;
	}

	// new blue color
	if((_color & 0b001)&&(bit)){
		val_b = 1;
	} else {
		val_b = 0;
	}

	// invert?
	if(_led_inverted){
		val_r = !val_r;
		val_g = !val_g;
		val_b = !val_b;
	}

	// update pins
	*_led_red = val_r;
	*_led_grn = val_g;
	*_led_blu = val_b;

	// decrement or reset counter
	if(_bit_cntr > 0){
		_bit_cntr--;
	} else {
		_bit_cntr = _highest_bit;
	}

}
