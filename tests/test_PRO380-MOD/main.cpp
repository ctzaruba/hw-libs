#include "byzance.h"
#include "PRO380_Mod.h"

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

void init(){

}

void loop() {

	PRO380_Mod electrometer(PRO380_MOD_ADDRESS, X11, X09, X12);

	uint16_t	tmp16;
	uint32_t	tmp32;
	float		tmpf;

	int			rc = 0;

	rc = electrometer.get_serial_number(&tmp32);
	if(!rc){
		to_computer("serial_number = 0x%08X\n", tmp32);
	}

	Thread::wait(1000);

	electrometer.get_meter_code(&tmp16);
	if(!rc){
		to_computer("meter_code = 0x%04X\n", tmp16);
	}

	Thread::wait(1000);

	electrometer.get_voltage_L3(&tmpf);
	if(!rc){
		to_computer("voltage L3 = %.3f\n", tmpf);
	}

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

