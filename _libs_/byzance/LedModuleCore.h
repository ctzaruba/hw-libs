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

class LedModuleCore{
public:

	LedModuleCore(DigitalOut* pin, bool led_inverted = false);
	//~LedModuleCore(){};

	void 			set(uint32_t sequence);

	void 			run();


protected:

	uint32_t		_sequence;
	int8_t			_bit_cntr;
	int8_t			_highest_bit;

	DigitalOut*		_pin;
	bool 			_led_inverted;

};



#endif /* BYZANCE_LEDMODULECORE_H_ */
