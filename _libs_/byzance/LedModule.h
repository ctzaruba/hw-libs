/*
 * LedModule.h
 *
 *  Created on: 20. 9. 2016
 *      Author: Viktor, Martin
 */

#ifndef BYZANCE_LEDMODULE_H_
#define BYZANCE_LEDMODULE_H_

#include "byzance_debug.h"
#include "ByzanceLogger.h"
/**
 * Pouziti:
 *
 * main.cpp:
 *
 * #include "mbed.h"
 * #include "LedModule.h"
 *
 * // Led diody definovany v souboru "LedModule.h" v prislusnem enumu
 * void main(uint8_t args){
 *		LedModule::set(LED_ID_RED, 1);	// Rozsvit LED red a nech ji svitit
 *		Thread::wait(1000);
 *
 *		LedModule::set(LED_ID_RED, 0b10100000);	// RED dvakrat blikne, pauza a znovu
 *		Thread::wait(1000);
 *
 *		LedModule::set(LED_ID_RED, 0);	// Zhasni LED red a nech ji vypnutou
 *		Thread::wait(1000);
 *
 *		LedModule::set(LED_ID_RGB, LED_COLOR_CYAN, 0b10);	// Blikej RGB LED danoáu barvou
 *		Thread::wait(1000);
 *
 * 		while(1){
 * 			LedModule::run();
 * 			Thread::wait(10);
 * 		}
 * }
 *
 */

#ifndef LEDMODULE_DEBUGGING_LEVEL
#define LEDMODULE_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if LEDMODULE_DEBUGGING
	#if LEDMODULE_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define LEDMODULE_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define LEDMODULE_LOG(...);		{}
	#endif

	#if LEDMODULE_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define LEDMODULE_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define LEDMODULE_ERROR(...);		{}
	#endif

	#if LEDMODULE_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define LEDMODULE_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define LEDMODULE_WARNING(...);	{}
	#endif

	#if LEDMODULE_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define LEDMODULE_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define LEDMODULE_INFO(...);	{}
	#endif

	#if LEDMODULE_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define LEDMODULE_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define LEDMODULE_DEBUG(...);		{}
	#endif

	#if LEDMODULE_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define LEDMODULE_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define LEDMODULE_TRACE(...);		{}
	#endif

#else
	#define LEDMODULE_LOG(...);		{}
	#define LEDMODULE_ERROR(...);		{}
	#define LEDMODULE_WARNING(...);	{}
	#define LEDMODULE_INFO(...);		{}
	#define LEDMODULE_DEBUG(...);		{}
	#define LEDMODULE_TRACE(...);		{}
#endif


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
#define		LED_CODE_CONNECTED				((uint32_t) 0b1100)
#define		LED_COLOR_CONNECTED				LED_COLOR_GREEN

#define		LED_CODE_DISCONNECTED			((uint32_t) 0b11111111111111111000000)
#define		LED_COLOR_DISCONNECTED			LED_COLOR_GREEN

#define		LED_CODE_BUSY					((uint32_t) 0b10)
#define		LED_COLOR_BUSY					LED_COLOR_VIOLET

class LedModule{
public:

	static bool				start(uint32_t ms);
	static bool				stop();
	static bool 			set(uint8_t color, uint32_t sequence);

protected:

	static bool				init();
	static void 			run(void);

	static DigitalOut		*_led_red;
	static DigitalOut		*_led_grn;
	static DigitalOut 		*_led_blu;

	static uint8_t			_color;
	static uint32_t			_sequence;
	static int8_t			_bit_cntr;
	static int8_t			_highest_bit;

	static bool 			_led_inverted;

	static bool				_enabled;
	static bool				_instance_exist;

	static Ticker			*_led_ticker;

private:
	LedModule(){};
    ~LedModule(){};
};


#endif /* BYZANCE_LEDMODULE_H_ */


