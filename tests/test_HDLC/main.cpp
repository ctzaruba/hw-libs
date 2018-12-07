#include "byzance.h"
#include "Logarex.h"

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

Thread thread_random;
Thread thread_broadcast;
Thread thread_rx;

HDLC* _hdlc;

uint32_t tmp32 = 0;

/*
 * generate data with some random length and with no sense
 */
void thread_random_function() {

	int rc = 0;
	uint32_t len = 0;

	uint8_t* buff_tx1;

	hdlc_header header;

	// some random header
	header.addr_dest	= 1;
	header.addr_src		= 1;
	header.protocol		= DST_SAP_SYM_HDLC;
	header.control		= CONTROL_DISC;

	// fill buffer with something
	buff_tx1 = (uint8_t*)malloc(256);
	if(buff_tx1 == NULL){
		to_computer("MALLOC FAILED\n");
		return;
	}

	int wait_time;

	while(1){

		len = rand() % 255;

		rc = _hdlc->tx(&header, buff_tx1, len);
		if(rc){
			to_computer("tx rc = %d\n", rc);
		}

		wait_time = rand() % 5;
		ThisThread::sleep_for(wait_time);

	}

}

/*
 * send broadcast over and over
 */
void thread_broadcast_function() {

	hdlc_header header;

	int rc = 0;

	// broadcast header
	header.addr_dest	= HDLC_ADDR_BROADCAST;
	header.addr_src		= HDLC_ADDR_SMGW;
	header.protocol		= DST_SAP_TLS_SML_COSEM;
	header.control		= CONTROL_UI;

	while(1){

		to_computer("sending broadcast\n");
		rc = _hdlc->tx(&header, NULL, 0);
		if(rc){
			to_computer("tx rc = %d\n", rc);
		}

		ThisThread::sleep_for(1000);

	}

}

/*
 * send broadcast over and over
 */
void thread_rx_function() {

	hdlc_header header;

	int rc = 0;

	uint32_t len = 0;

	uint8_t* buff_rx;

	buff_rx = (uint8_t*)malloc(256);

	int wait_time;

	while(1){

		wait_time = rand() % 10;

		//to_computer("rx running\n");

		rc = _hdlc->rx(&header, buff_rx, &len, wait_time);
		if(rc){
			if(rc!=-10){ // no data
				to_computer("rx rc = %d\n", rc);
			}
		} else {
			to_computer("rx len = %d\n", len);
		}

		wait_time = rand() % 10;

		ThisThread::sleep_for(wait_time);

	}

}

void init(){

	//_hdlc = new HDLC(X06, X07, X05); // gateway pinset
	_hdlc = new HDLC(X11, X09, X12); // devkit pinset
	if(_hdlc == NULL){
		to_computer("MALLOC FAILED\n");
		return;
	}

	thread_random.start(&thread_random_function);
	thread_broadcast.start(&thread_broadcast_function);
	thread_rx.start(&thread_rx_function);

}

void loop() {

	to_computer("IODA running...; ip = %s\n", Byzance::get_ip_address());
	Byzance::get_uptime(&tmp32);
	to_computer("IODA running...; uptime = %d\n", tmp32);


	ThisThread::sleep_for(1000);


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

