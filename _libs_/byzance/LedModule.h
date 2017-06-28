/*
 * LedModule.h
 *
 *  Created on: 20. 9. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_LEDMODULE_H_
#define BYZANCE_LEDMODULE_H_

#include "LedModuleCore.h"


// Definice moznych barevnych kodu RGB LED na GEN3 HW (GEN2.0 a GEN2.1 s oddelenymi LED (green, red, sys) nic takoveho nepotrebuje)
enum led_color_enum {
	LED_COLOR_RED =							((uint32_t) 0b100),
	LED_COLOR_GREEN =						((uint32_t) 0b010),
	LED_COLOR_BLUE =						((uint32_t) 0b001),
	LED_COLOR_ORANGE =						((uint32_t) 0b110),
	LED_COLOR_VIOLET =						((uint32_t) 0b101),
	LED_COLOR_CYAN =						((uint32_t) 0b011),
	LED_COLOR_WHITE =						((uint32_t) 0b111),
	LED_COLOR_BLACK =						((uint32_t) 0b000)
};


// Definice barevnych a blikacich kodu pro zde vyjmenovane stavy systemu
// https://wiki.byzance.cz/wiki/doku.php?id=errorcodes:led_signalizace
#define		LED_CODE_CONNECTED				((uint32_t) 0b111000)
#define		LED_COLOR_CONNECTED				LED_COLOR_GREEN

#define		LED_CODE_DISCONNECTED			((uint32_t) 0b11111111111111111000000)
#define		LED_COLOR_DISCONNECTED			LED_COLOR_GREEN

#define		LED_CODE_ENUMERATION_DISABLED	((uint32_t) 0b101000000000000)
#define		LED_COLOR_ENUMERATION_DISABLED	LED_COLOR_GREEN

#define		LED_CODE_CONNECTION_LOST		((uint32_t) 0b11111111111111111001001)
#define		LED_CODE_BUSY					((uint32_t) 0b10)
#define		LED_COLOR_CONNECTION_LOST		LED_COLOR_ORANGE

#define		LED_CODE_UPLOADING				((uint32_t) 0b10)
#define		LED_COLOR_UPLOADING				LED_COLOR_RED


// Definice identifikatoru LED napric generacemi HW
enum led_id_enum {
	LED_ID_SYS = 0,	// GEN 2.0, GEN 2.1
	LED_ID_RED,		// GEN 2.0, GEN 2.1
	LED_ID_GREEN,	// GEN 2.0, GEN 2.1
	LED_ID_RGB		// YODAG3E 180517
};


class LedModuleCore;

class LedModule{
public:
	static void				init();
	static void				start(uint32_t ms);
	static void				stop();
	static void 			set(led_id_enum led, uint32_t state);
	static void 			set(led_id_enum led, uint8_t color, uint32_t state);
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


