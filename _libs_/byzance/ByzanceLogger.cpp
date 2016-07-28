#include "ByzanceLogger.h"

Serial *ByzanceLogger::_serial;
uint8_t ByzanceLogger::_log_level = LOGGER_LEVEL_NONE;

void ByzanceLogger::init_serial(PinName serial_tx, PinName serial_rx){
	ByzanceLogger::_serial = new Serial(serial_tx, serial_rx);
}

void ByzanceLogger::set_level(LoggerLevel_TypeDef level){
	_log_level = level;
}

void ByzanceLogger::log(const char* format, ...){

	if (ByzanceLogger::_serial != NULL) {
		if(_log_level>=LOGGER_LEVEL_LOG){

			ByzanceLogger::_serial->printf("[LOG]");

			va_list arg;
			va_start (arg, format);
			ByzanceLogger::_serial->vprintf(format, arg);
			va_end (arg);
		}
	}
}

void ByzanceLogger::error(const char* format, ...){

	if (ByzanceLogger::_serial != NULL) {
		if(_log_level>=LOGGER_LEVEL_ERROR){

			ByzanceLogger::_serial->printf("[ERR]");

			va_list arg;
			va_start (arg, format);
			ByzanceLogger::_serial->vprintf(format, arg);
			va_end (arg);
		}
	}
}

void ByzanceLogger::warning(const char* format, ...){
	if (ByzanceLogger::_serial != NULL) {
		if(_log_level>=LOGGER_LEVEL_WARNING){

			ByzanceLogger::_serial->printf("[WRN]");

			va_list arg;
			va_start (arg, format);
			ByzanceLogger::_serial->vprintf(format, arg);
			va_end (arg);
		}
	}
}

void ByzanceLogger::info(const char* format, ...){
	if (ByzanceLogger::_serial != NULL) {
		if(_log_level>=LOGGER_LEVEL_INFO){

			ByzanceLogger::_serial->printf("[INF]");

			va_list arg;
			va_start (arg, format);
			ByzanceLogger::_serial->vprintf(format, arg);
			va_end (arg);
		}
	}
}

void ByzanceLogger::debug(const char* format, ...){
	if (ByzanceLogger::_serial != NULL) {
		if(_log_level>=LOGGER_LEVEL_DEBUG){

			//ByzanceLogger::_serial->printf("[DBG]");

			va_list arg;
			va_start (arg, format);
			ByzanceLogger::_serial->vprintf(format, arg);
			va_end (arg);
		}
	}
}

void ByzanceLogger::trace(const char* format, ...){
	if (ByzanceLogger::_serial != NULL) {
		if(_log_level>=LOGGER_LEVEL_TRACE){

			ByzanceLogger::_serial->printf("[TRC]");

			va_list arg;
			va_start (arg, format);
			ByzanceLogger::_serial->vprintf(format, arg);
			va_end (arg);
		}
	}
}

