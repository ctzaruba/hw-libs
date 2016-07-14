#include "ByzanceLogger.h"

Serial *ByzanceLogger::_serial;

void ByzanceLogger::init_serial(PinName serial_tx, PinName serial_rx){
	ByzanceLogger::_serial = new Serial(serial_tx, serial_rx);
}

void ByzanceLogger::debug(const char* format, ...){
	if (ByzanceLogger::_serial != NULL) {
		   va_list arg;

		   va_start (arg, format);
		   ByzanceLogger::_serial->vprintf(format, arg);
		   va_end (arg);

	}
}

