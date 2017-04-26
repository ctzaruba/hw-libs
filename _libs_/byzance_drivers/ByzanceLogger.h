#ifndef _BYZANCE_LOGGER_H
#define _BYZANCE_LOGGER_H

#include "mbed.h"

#include <string>

typedef enum
{
	LOGGER_LEVEL_LOG		= (int8_t)-1,
	LOGGER_LEVEL_NONE		= (int8_t)0,
	LOGGER_LEVEL_ERROR		= (int8_t)1,
	LOGGER_LEVEL_WARNING	= (int8_t)2,
	LOGGER_LEVEL_INFO		= (int8_t)3,
	LOGGER_LEVEL_DEBUG		= (int8_t)4,
	LOGGER_LEVEL_TRACE		= (int8_t)5
} LoggerLevel_TypeDef;

class ByzanceLogger {

public:

	static void init_serial(PinName serial_tx, PinName serial_rx);
	static void set_baud(int baud);
	static void get_serial(Serial* serial);

	static void set_level(LoggerLevel_TypeDef level);
	static void enable_prefix(bool prefix = true);

	/*
	 *
	 */
	static void log(const char* format, ...);
	static void error(const char* format, ...);
	static void warning(const char* format, ...);
	static void info(const char* format, ...);
	static void debug(const char* format, ...);
	static void trace(const char* format, ...);

protected:

	static Serial *_serial;
	static uint8_t _log_level;
	static bool _log_prefix;

private:

    ByzanceLogger() {};
    ~ByzanceLogger() {};
};

#endif /* _BYZANCE_LOGGER_H */
