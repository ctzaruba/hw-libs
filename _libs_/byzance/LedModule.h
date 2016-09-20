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



enum class led_id_enum {
	LED_ID_SYS = 0,
	LED_ID_RED,
	LED_ID_GREEN
};




class LedModuleCore{
public:
	LedModuleCore(DigitalOut * led_core, uint32_t state);
	~LedModuleCore(){};
	void set(uint32_t state, bool delay);
	void run();


protected:
	DigitalOut		*_led_core;

	uint16_t		_state;
	bool			_delay;
	int8_t			_bit_cntr;
	int8_t			_delay_cntr;
	uint16_t		_speed;
	uint16_t		_speed_cntr;
	int8_t			_highest_bit;
	bool			_instance_exist;

};






class LedModule{
public:
	static void init(void);
	static void set(led_id_enum led, uint32_t state, bool delay = false);
	static void run(void);

protected:
	static DigitalOut		*_led_red;
	static DigitalOut		*_led_green;
	static DigitalOut 		*_led_sys;
	static LedModuleCore	*_led_core_red;
	static LedModuleCore	*_led_core_green;
	static LedModuleCore	*_led_core_sys;

	static bool				_instance_exist;

private:
	LedModule(){};
    ~LedModule(){};
};






#endif /* BYZANCE_LEDMODULE_H_ */


