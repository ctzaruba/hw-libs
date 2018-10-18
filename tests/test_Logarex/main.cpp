#include "byzance.h"
#include "Logarex.h"
#include "cosem_objects.h"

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

Logarex electrometer(X11, X09, X12);

void init(){

	electrometer.search_device();

	Thread::wait(1000);

	/*
	//char entry0[] 	= {0x01, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x00}; // fw version
	//char entry0[] 	= {0x01, 0x00, 0x01, 0x08, 0x00, 0xFF, 0x80, 0x02, 0x00}; // Meter reading for active energy in the direction +A
	//char entry0[] 	= {0x01, 0x00, 0x96, 0x02, 0x00, 0x00, 0x00, 0x01, 0x00}; // Device firmware version
	 */

	cosem_obj request = COSEM_DEVICE_FIRMWARE_VER_1_0_0_2_0_0;
	electrometer.send_request(&request);
	Thread::wait(1000);

}

void loop() {

	to_computer("IODA running...; ip = %s\n", Byzance::get_ip_address());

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

