/*
 * LedModule.h
 *
 *  Created on: 20. 9. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_LEDMODULE_H_
#define BYZANCE_LEDMODULE_H_

#include "LedModuleCore.h"



// https://wiki.byzance.cz/wiki/doku.php?id=errorcodes:led_signalizace
#define		LED_CODE_CONNECTED				((uint32_t) 0b111000)
#define		LED_CODE_DISCONNECTED			((uint32_t) 0b11111111111111111000000)
#define		LED_CODE_ENUMERATION_DISABLED	((uint32_t) 0b101000000000000)
#define		LED_CODE_CONNECTION_LOST		((uint32_t) 0b11111111111111111001001)
#define		LED_CODE_UPLOADING				((uint32_t) 0b10)


enum led_id_enum {
	LED_ID_SYS = 0,
	LED_ID_RED,
	LED_ID_GREEN
};


class LedModuleCore;

class LedModule{
public:
	static void				init();
	static void				start(uint32_t ms);
	static void				stop();
	static void 			set(led_id_enum led, uint32_t state, bool delay = false);
	static uint32_t 		get(led_id_enum led);

	/*
	static void 			set_speed(uint16_t speed);
	static void 			set_speed(led_id_enum led, uint16_t speed);
	static uint16_t 		get_speed(led_id_enum led);
	*/

protected:

	static void 			run(void);

	static DigitalOut		*_led_red;
	static DigitalOut		*_led_green;
	static DigitalOut 		*_led_sys;
	static LedModuleCore	*_led_core_red;
	static LedModuleCore	*_led_core_green;
	static LedModuleCore	*_led_core_sys;

	static bool				_instance_exist;

	static Ticker			*_led_ticker;

private:
	LedModule(){};
    ~LedModule(){};
};






#endif /* BYZANCE_LEDMODULE_H_ */


