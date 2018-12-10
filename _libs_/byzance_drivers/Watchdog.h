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

class Watchdog {
public:
	static Watchdog* instance();
	void configure(float timeout);
    void service();

    /*
     * load reset source from flash, clear it and keep in RAM
     */
    uint32_t reset_source();
    uint32_t reset_source(char *txt);

private:

	Watchdog();
	static Watchdog*	_inst;
	uint32_t			_reset_source;
};

#endif /* BYZANCE_DRIVERS_WATCHDOG_H_ */
