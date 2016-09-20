#include "LedModule.h"

DigitalOut		*LedModule::led_red;
DigitalOut		*LedModule::led_green;
DigitalOut 		*LedModule::led_sys;

bool			LedModule:: _instance_exist;
uint16_t		LedModule:: _state;
bool			LedModule::	_delay;
int8_t			LedModule:: _bit_cntr;
int8_t			LedModule:: _delay_cntr;
uint16_t		LedModule:: _speed;
uint16_t		LedModule:: _speed_cntr;
int8_t			LedModule:: _highest_bit;



LedModule::LedModule(void){
	led_red = new DigitalOut(LED_RED, 0);
	led_green = new DigitalOut(LED_GREEN, 0);
	led_sys = new DigitalOut(LED_SYS, 0);
};


void LedModule::init(void){
	if(_instance_exist){
		return;
	}
	LedModule();
	_state = 0;
	_delay = false;
	_bit_cntr = 0;
	_delay_cntr = 0;
	_speed = LED_MODULE_SPEED;
	_speed_cntr = 0;
	_highest_bit = LED_MODULE_SIZE;

	*led_green = 1; *led_red = 1; *led_sys = 1;	 wait_ms(200);
	*led_green = 0; *led_red = 0; *led_sys = 0;
}



void LedModule::set_system(uint32_t	state, bool delay){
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


void LedModule::run(void) {
	// Reseni celkove rychlosti modulu.
	if(_speed_cntr < _speed){
		_speed_cntr++;
		return;
	}
	_speed_cntr = 0;


	// Jestlize mam udelat pauzu mezi kody, bude LED zhasnuta
	if (_delay_cntr > 0){
		_delay_cntr--;
		*led_sys = 0;
		return;
	}

	// Rozsvitim podle aktualniho bitu
	//ByzanceLogger::log("LED: value = %d\n", (_state & (1 << _bit_cntr)) == 0 ? 0 : 1);
	*led_sys = (_state & (1 << _bit_cntr)) == 0 ? 0 : 1;
	_bit_cntr--;

	// Zkontroluji, jestli uz nejsem na poslednim bitu.
	if(_bit_cntr == -1){
		_bit_cntr = _highest_bit;

		// Vyzaduje se po me pauza mezi kody?
		_delay == true ? _delay_cntr = LED_MODULE_SIZE/3 : _delay_cntr = 0;
	}


}










