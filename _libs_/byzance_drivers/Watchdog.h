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
#include "struct_resetsource.h"

class Watchdog {
public:
	static Watchdog* instance();
	void configure(float timeout);
    void service();

    void get_reset_source(struct_resetsource* src);
    void get_reset_source(char *txt);

private:

    /*
     * load reset source from flash, clear it and keep in RAM
     */
    void load_reset_source();

	Watchdog();
	static Watchdog*	_inst;
	struct_resetsource	_reset_source;
};

#endif /* BYZANCE_DRIVERS_WATCHDOG_H_ */
