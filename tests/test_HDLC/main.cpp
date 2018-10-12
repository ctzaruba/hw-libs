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

	//electrometer.attach_msg_received(received_func);

}

void loop() {

	/*
	uint8_t buff[7];
	uint8_t buff_rx[128];
	int len = 0;

	buff[0] = 0xA0;
	buff[1] = 0x09;
	buff[2] = 0xFE;
	buff[3] = 0x03;
	buff[4] = 0x02;
	buff[5] = 0x03;
	buff[6] = 0x13;

	electrometer.tx(buff, 7);

	electrometer.rx(buff_rx, &len);

	to_computer("len = %d\n", len);

	for(uint32_t i = 0; i<len; i++) {
		to_computer("rx[i] = 0x%02X\n", buff_rx[i]);
	}

	to_computer("******************\n");
	*/

	/*
	if(msg){
		to_computer("received frame\n");
		msg = false;
	}
	*/
	hdlc_slave device;
	electrometer.search_device(&device);

	Thread::wait(1000);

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

