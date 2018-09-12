#include "byzance.h"
#include "Modbus.h"

#include "PRO380-MOD_registers.h"

void to_computer(const char* format, ...);

#define PRO380_MOD_ADDRESS	0x01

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

Modbus electrometer(X11, X09, X12);

void init(){

}

void loop() {


	pc.printf("modbus test\n");

	uint16_t el_data[2];
	el_data[0] = (uint16_t)PRO380_MOD_REG_SERIAL_NUMBER_ADDR;
	el_data[1] = (uint16_t)PRO380_MOD_REG_SERIAL_NUMBER_LEN;

	electrometer.transfer(PRO380_MOD_ADDRESS, READ_HOLDING_REGISTERS, el_data, 4);

	//Thread::wait(10);

	uint8_t rx_data[32];
	int len = 0;
	int rc = 0;

	rc = electrometer.read(rx_data, &len);
	if(!rc){
		to_computer("len = %d\n", len);

		for(int i = 0; i< len; i++){
			to_computer("rx_byte[%d] = 0x%02X\n", i, rx_data[i]);
		}

	} else {
		to_computer("nothing received\n");
	}

	//electrometer.get_cnt();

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

