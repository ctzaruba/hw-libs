#include "byzance.h"
#include "Logarex.h"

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

Logarex electrometer(X11, X09, X12);

hdlc_slave	device_list[8];
uint32_t	device_counter;

void init(){

}

char buff8[8];
char server_id[32];

void loop() {

	electrometer.search_device(device_list, &device_counter);

	to_computer("found %d devices\n", device_counter);

	for(uint32_t i = 0; i<device_counter; i++){

		server_id[0] = 0x00;

		// first 10 bytes is valid lmn_subs name; convert it from bin to ASCII
		for(uint32_t j = 0; j<10; j++){
			sprintf(buff8,"%02X", device_list[i].lmn_subsc[j]);
			strcat(server_id, buff8);
		}

		to_computer("- addr = 0x%02X; Server-ID = %s\n", device_list[i].addr, server_id);
	}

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

