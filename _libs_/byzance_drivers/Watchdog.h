/*
 * watchdog.h
 *
 *  Created on: 17. 11. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_DRIVERS_WATCHDOG_H_
#define BYZANCE_DRIVERS_WATCHDOG_H_

#include "mbed.h"
#include "byzance_debug.h"

#if !defined(BYZANCE_BOOTLOADER)
#include "ByzanceLogger.h"
#else
#undef WATCHDOG_DEBUGGING
#endif

// Typy prenasenych binarek.
enum RESET_SOURCE_TYPE : uint8_t{
	RESET_SOURCE_PIN = 0,
	RESET_SOURCE_POR,
	RESET_SOURCE_SW,
	RESET_SOURCE_IWD,
	RESET_SOURCE_WWD,
	RESET_SOURCE_LOW_POWER,
	RESET_SOURCE_UNKNOWN = 0xFF
};

#ifndef WATCHDOG_DEBUGGING_LEVEL
#define WATCHDOG_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if WATCHDOG_DEBUGGING
	#if WATCHDOG_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define WATCHDOG_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define WATCHDOG_LOG(...);		{}
	#endif

	#if WATCHDOG_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define WATCHDOG_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define WATCHDOG_ERROR(...);		{}
	#endif

	#if WATCHDOG_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define WATCHDOG_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define WATCHDOG_WARNING(...);	{}
	#endif

	#if WATCHDOG_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define WATCHDOG_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define WATCHDOG_INFO(...);	{}
	#endif

	#if WATCHDOG_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define WATCHDOG_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define WATCHDOG_DEBUG(...);		{}
	#endif

	#if WATCHDOG_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define WATCHDOG_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define WATCHDOG_TRACE(...);		{}
	#endif

#else
	#define WATCHDOG_LOG(...);		{}
	#define WATCHDOG_ERROR(...);		{}
	#define WATCHDOG_WARNING(...);	{}
	#define WATCHDOG_INFO(...);		{}
	#define WATCHDOG_DEBUG(...);		{}
	#define WATCHDOG_TRACE(...);		{}
#endif

class Watchdog {
public:
	static Watchdog* instance();
	void configure(float timeout);
    void service();
    // WatchdogCausedReset identifies if the cause of the system
    // reset was the Watchdog
    RESET_SOURCE_TYPE caused_reset();
    RESET_SOURCE_TYPE caused_reset(char *txt);

private:
	static Watchdog* _inst;
	Watchdog();
	RESET_SOURCE_TYPE reset_source;
};

#endif /* BYZANCE_DRIVERS_WATCHDOG_H_ */
