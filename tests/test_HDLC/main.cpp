#include "byzance.h"
#include "HDLC_logic.h"

void to_computer(const char* format, ...);

void received_func();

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

bool msg = false;

//HDLC electrometer(X11, X09, X12);

HDLC_logic electrometer(X11, X09, X12);

void init(){

}

void loop() {

	electrometer.search_device();

	Thread::wait(1000);

	/*
	electrometer.request_device();
	Thread::wait(1000);
	*/

}

void received_func(){
	msg = true;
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

