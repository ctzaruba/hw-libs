#ifndef _BYZANCE_LOGGER_H
#define _BYZANCE_LOGGER_H

#include "mbed.h"

#include <string>

class ByzanceLogger {

public:

	static void init_serial(PinName serial_tx, PinName serial_rx);
	static void debug(const char* format, ...);

protected:

	static Serial *_serial;

private:

    ByzanceLogger() {};
    ~ByzanceLogger() {};
};

#endif
