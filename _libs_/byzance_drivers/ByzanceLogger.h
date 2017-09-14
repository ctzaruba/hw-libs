#ifndef _BYZANCE_LOGGER_H
#define _BYZANCE_LOGGER_H

#include "mbed.h"
#include <string>
#if defined(TARGET_BYZANCE_YODAG2) 				|| \
	defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)	|| \
	defined(TARGET_BYZANCE_YODAG3E) 			|| \
	defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
#include "USBSerial.h"
#endif

typedef enum {
	LOGGER_LEVEL_LOG		= (int8_t)-1,
	LOGGER_LEVEL_NONE		= (int8_t)0,
	LOGGER_LEVEL_ERROR		= (int8_t)1,
	LOGGER_LEVEL_WARNING	= (int8_t)2,
	LOGGER_LEVEL_INFO		= (int8_t)3,
	LOGGER_LEVEL_DEBUG		= (int8_t)4,
	LOGGER_LEVEL_TRACE		= (int8_t)5
} LoggerLevel_t;

typedef enum{
	LOGGER_SOURCE_SERIAL	= 0,
	LOGGER_SOURCE_USB		= 1,
} LoggerSource_t;

#define LOGGER_BUFFER_SIZE	256

#define LOGGER_MUTEX_TIMEOUT 100

#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) || \
	defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)

#define LOGGER_MUTEX_DEFINITION_H

#define LOGGER_MUTEX_DEFINITION_C

#define	LOGGER_MUTEX_LOCK

#define	LOGGER_MUTEX_UNLOCK

#else

#define LOGGER_MUTEX_DEFINITION_H	static Mutex _lock

#define LOGGER_MUTEX_DEFINITION_C	Mutex	ByzanceLogger::_lock

#define	LOGGER_MUTEX_LOCK \
	if(_lock.lock(LOGGER_MUTEX_TIMEOUT)!=osOK){\
		return -2;\
	}\

#define	LOGGER_MUTEX_UNLOCK _lock.unlock()

#endif

class ByzanceLogger {

public:

	static void init(Serial *serial);

#if defined(TARGET_BYZANCE_YODAG2) 				|| \
	defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)	|| \
	defined(TARGET_BYZANCE_YODAG3E) 			|| \
	defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
	static void init(USBSerial *serial);
#endif

	static void set_baud(int baud);

	static void set_level(LoggerLevel_t level);
	static void enable_prefix(bool prefix = true);

	/*
	 *
	 */
	static int	log(const char* format, ...);
	static int	error(const char* format, ...);
	static int	warning(const char* format, ...);
	static int	info(const char* format, ...);
	static int	debug(const char* format, ...);
	static int	trace(const char* format, ...);

protected:

	static Serial		*_serial;

#if defined(TARGET_BYZANCE_YODAG2) 				|| \
	defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)	|| \
	defined(TARGET_BYZANCE_YODAG3E) 			|| \
	defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
	static USBSerial	*_usb;
#endif

	static bool			_initialised;

	static LoggerSource_t _log_source;

	static LoggerLevel_t _log_level;
	static bool _log_prefix;

	static char _log_buffer[LOGGER_BUFFER_SIZE];

	LOGGER_MUTEX_DEFINITION_H;

	static void write_to_itf(const char* data);

private:

    ByzanceLogger() {};
    ~ByzanceLogger() {};
};

#endif /* _BYZANCE_LOGGER_H */
