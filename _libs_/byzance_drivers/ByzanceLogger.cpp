#include "ByzanceLogger.h"

Serial		*ByzanceLogger::_serial;
USBSerial	*ByzanceLogger::_usb;

bool		ByzanceLogger::_initialised;

LoggerSource_t ByzanceLogger::_log_source;

LoggerLevel_t ByzanceLogger::_log_level = LOGGER_LEVEL_NONE;

// prefix default: enable
bool ByzanceLogger::_log_prefix = true;

char ByzanceLogger::_log_buffer[LOGGER_BUFFER_SIZE];

void ByzanceLogger::init(Serial *serial){
	ByzanceLogger::_serial = serial;
	_log_source = LOGGER_SOURCE_SERIAL;
	_initialised = true;
}


void ByzanceLogger::init(USBSerial *serial){
	ByzanceLogger::_usb = serial;
	_log_source = LOGGER_SOURCE_USB;
	_initialised = true;
}

void ByzanceLogger::set_level(LoggerLevel_t level){
	_log_level = level;
}

void ByzanceLogger::enable_prefix(bool prefix){
	_log_prefix = prefix;
}

int ByzanceLogger::log(const char* format, ...){

	int rc = 0;

	if (ByzanceLogger::_initialised) {
		if(_log_level>=LOGGER_LEVEL_LOG){

			if(_log_prefix){
				write_to_itf("[LOG]");
			}

			va_list arg;
			va_start (arg, format);
			rc = vsnprintf(_log_buffer, LOGGER_BUFFER_SIZE, format, arg);
			va_end (arg);

			if(rc>0){
				write_to_itf(_log_buffer);
			}

			return rc;
		}
	}

	return -1;
}

int ByzanceLogger::error(const char* format, ...){

	int rc = 0;

	if (ByzanceLogger::_initialised) {
		if(_log_level>=LOGGER_LEVEL_ERROR){

			if(_log_prefix){
				write_to_itf("[ERR]");
			}

			va_list arg;
			va_start (arg, format);
			rc = vsnprintf(_log_buffer, LOGGER_BUFFER_SIZE, format, arg);
			va_end (arg);

			if(rc>0){
				write_to_itf(_log_buffer);
			}

			return rc;
		}
	}

	return -1;
}

int ByzanceLogger::warning(const char* format, ...){

	int rc = 0;

	if (ByzanceLogger::_initialised) {
		if(_log_level>=LOGGER_LEVEL_WARNING){

			if(_log_prefix){
				write_to_itf("[WRN]");
			}

			va_list arg;
			va_start (arg, format);
			rc = vsnprintf(_log_buffer, LOGGER_BUFFER_SIZE, format, arg);
			va_end (arg);

			if(rc>0){
				write_to_itf(_log_buffer);
			}

			return rc;
		}
	}

	return -1;
}

int ByzanceLogger::info(const char* format, ...){

	int rc = 0;

	if (ByzanceLogger::_initialised) {
		if(_log_level>=LOGGER_LEVEL_INFO){

			if(_log_prefix){
				write_to_itf("[INF]");
			}

			va_list arg;
			va_start (arg, format);
			rc = vsnprintf(_log_buffer, LOGGER_BUFFER_SIZE, format, arg);
			va_end (arg);

			if(rc>0){
				write_to_itf(_log_buffer);
			}

			return rc;
		}
	}

	return -1;
}

int ByzanceLogger::debug(const char* format, ...){

	int rc = 0;

	if (ByzanceLogger::_initialised) {
		if(_log_level>=LOGGER_LEVEL_DEBUG){

			if(_log_prefix){
				write_to_itf("[DBG]");
			}

			va_list arg;
			va_start (arg, format);
			rc = vsnprintf(_log_buffer, LOGGER_BUFFER_SIZE, format, arg);
			va_end (arg);

			if(rc>0){
				write_to_itf(_log_buffer);
			}

			return rc;
		}
	}

	return -1;
}

int ByzanceLogger::trace(const char* format, ...){

	int rc = 0;

	if (ByzanceLogger::_initialised) {
		if(_log_level>=LOGGER_LEVEL_TRACE){

			if(_log_prefix){
				write_to_itf("[TRC]");
			}

			va_list arg;
			va_start (arg, format);
			rc = vsnprintf(_log_buffer, LOGGER_BUFFER_SIZE, format, arg);
			va_end (arg);

			if(rc>0){
				write_to_itf(_log_buffer);
			}

			return rc;
		}
	}

	return -1;
}

void ByzanceLogger::write_to_itf(const char* data){

	switch(_log_source){
		case LOGGER_SOURCE_SERIAL:
			ByzanceLogger::_serial->printf(data);
			break;
		case LOGGER_SOURCE_USB:
			ByzanceLogger::_usb->printf(data);
			break;
	}
}

