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
#include "ByzanceLogger.h"

// Typy prenasenych binarek.
enum RESET_SOURCE_TYPE{
	RESET_SOURCE_PIN		= 1<<1,
	RESET_SOURCE_POR		= 1<<2,
	RESET_SOURCE_SW			= 1<<3,
	RESET_SOURCE_IWD		= 1<<4,
	RESET_SOURCE_WWD 		= 1<<5,
	RESET_SOURCE_LOW_POWER	= 1<<6,
};

class Watchdog {
public:
	static Watchdog* instance();
	void configure(float timeout);
    void service();
    // WatchdogCausedReset identifies if the cause of the system
    // reset was the Watchdog
    uint8_t caused_reset();
    uint8_t caused_reset(char *txt);

private:
	static Watchdog* _inst;
	Watchdog();
	uint8_t _reset_source;
};

#endif /* BYZANCE_DRIVERS_WATCHDOG_H_ */
