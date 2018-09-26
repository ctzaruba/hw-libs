#include "byzance.h"
#include "HDLC.h"

void to_computer(const char* format, ...);

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

void pre_init(){

	#if BYZANCE_OVER_USB
		ByzanceLogger::init(&usb);
	#else
		ByzanceLogger::init(&pc);
		pc.baud(115200);
	#endif

	ByzanceLogger::set_level(DEBUG_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

}

HDLC electrometer(X11, X09, X12);

void init(){

}

void loop() {

	uint8_t buff[10];

	buff[0] = 0xA0;
	buff[1] = 0x09;
	buff[2] = 0xFE;
	buff[3] = 0x03;
	buff[4] = 0x02;
	buff[5] = 0x03;
	buff[6] = 0x13;

	/*
	for(uint32_t i = 0; i<10; i++){
		buff[i] = i;
	}
	*/

	electrometer.sendFrame(buff, 7);

	Thread::wait(1000);

}

void to_computer(const char* format, ...){

	char buffer[256];

	va_list arg;
	va_start (arg, format);
	vsnprintf(buffer, 256, format, arg);
	va_end (arg);

	#if BYZANCE_OVER_USB
		usb.printf(buffer);
	#else
		pc.printf(buffer);
	#endif

}

