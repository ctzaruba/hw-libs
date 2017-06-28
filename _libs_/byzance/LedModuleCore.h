/*
 * LedModuleCore.h
 *
 *  Created on: 20. 9. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_LEDMODULECORE_H_
#define BYZANCE_LEDMODULECORE_H_

#include "mbed.h"

#define		LED_MODULE_SIZE			32		// Maximalni delka binarni sekvence
#define		LED_MODULE_SPEED		1		// Rycglost vykonavani led modulu (nuzsi cislo -> rychlejsi beh, min. 0)



class LedModuleCore{
public:
	LedModuleCore(DigitalOut * led_core, uint32_t state, bool led_inverted = false);
	~LedModuleCore(){};

	void 			set(uint32_t state, bool delay);
	uint32_t 		get(void);

	/*
	void 			set_speed(uint16_t speed);
	uint16_t 		get_speed(void);
	*/

	void 			run();


protected:
	DigitalOut		*_led_core;

	uint32_t		_state;
	bool			_delay;
	int8_t			_bit_cntr;
	int8_t			_delay_cntr;
	uint16_t		_speed;
	uint16_t		_speed_cntr;
	int8_t			_highest_bit;
	bool			_instance_exist;
	bool 			_led_inverted;

};



#endif /* BYZANCE_LEDMODULECORE_H_ */
