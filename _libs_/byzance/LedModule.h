/*
 * LedModule.h
 *
 *  Created on: 20. 9. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_LEDMODULE_H_
#define BYZANCE_LEDMODULE_H_

#include "byzance.h"



#define		LED_MODULE_SIZE			32
#define		LED_MODULE_SPEED		6



#define		LED_MODULE_CODE_CONNECTED				((uint32_t) 0b111000)
#define		LED_MODULE_CODE_DISCONNECTED			((uint32_t) 0b1111111111111110000000)
#define		LED_MODULE_CODE_ENUEMRATION_DISABLED	((uint32_t) 0b101000000000000)
#define		LED_MODULE_CODE_ENUEMRATION_XXX			((uint32_t) 0b100000000000000)


class LedModule{
	public:
		static void init(void);
		static void set_system(uint32_t	state, bool delay = false);
		static void run(void);




	protected:

		static DigitalOut		*led_red;
		static DigitalOut		*led_green;
		static DigitalOut 		*led_sys;

		static bool				_instance_exist;
		static uint16_t			_state;
		static bool				_delay;
		static int8_t			_bit_cntr;
		static int8_t			_delay_cntr;
		static uint16_t			_speed;
		static uint16_t			_speed_cntr;
		static int8_t			_highest_bit;


		LedModule(void);
	    ~LedModule(){};
};

#endif /* BYZANCE_LEDMODULE_H_ */


