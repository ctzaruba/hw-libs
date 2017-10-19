/*
 * TLC59116.h
 *
 *  Created on: 18. 10. 2017
 *      Author: Viktor
 */

#ifndef TLC59116_H_
#define TLC59116_H_


#include "mbed.h"

#include "byzance_debug.h"
#include "ByzanceLogger.h"

#ifndef TLC59116_DEBUGGING_LEVEL
#define TLC59116_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if TLC59116_DEBUGGING
	#if TLC59116_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define TLC59116_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define TLC59116_LOG(...);		{}
	#endif

	#if TLC59116_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define TLC59116_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define TLC59116_ERROR(...);		{}
	#endif

	#if TLC59116_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define TLC59116_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define TLC59116_WARNING(...);	{}
	#endif

	#if TLC59116_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define TLC59116_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define TLC59116_INFO(...);	{}
	#endif

	#if TLC59116_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define TLC59116_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define TLC59116_DEBUG(...);		{}
	#endif

	#if TLC59116_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define TLC59116_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define TLC59116_TRACE(...);		{}
	#endif

#else
	#define TLC59116_LOG(...);			{}
	#define TLC59116_ERROR(...);		{}
	#define TLC59116_WARNING(...);		{}
	#define TLC59116_INFO(...);			{}
	#define TLC59116_DEBUG(...);		{}
	#define TLC59116_TRACE(...);		{}
#endif



#define TLC59116_DEFAULT_ADDRESS		((uint8_t)0b11011110)

class TLC59116 {
    public:
		TLC59116();
		uint32_t initialize(PinName sda, PinName scl);

		uint32_t led_on(uint32_t param);

    private:
		uint8_t _addr;
		I2C*	_i2c;


};


#endif /* TLC59116_H_ */
