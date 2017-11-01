#include "byzance.h"

DigitalOut ledRed(LED_RED);
DigitalOut ledGreen(LED_GREEN);
DigitalOut ledBlue(LED_BLUE);

Timer t;

#define BYZANCE_OVER_USB 1

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

bool user_controlled = 0;

void to_computer(const char* format, ...);

void pre_init(){

	#if BYZANCE_OVER_USB
		ByzanceLogger::init(&usb);
	#else
		ByzanceLogger::init(&pc);
		pc.baud(115200);
	#endif

	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);
}

void init(){

	to_computer("main: LED Module test\n");

	Byzance::led_module(false);

	t.start();
}

void loop() {

	// every even 10 seconds blink from user scope
	if(t.read_ms()>10000) {

		user_controlled = !user_controlled;

		if(user_controlled){
			to_computer("main: user is blinking\n");
			Byzance::led_module(false);
		} else {
			to_computer("main: byzance is blinking\n");
			Byzance::led_module(true);
		}

		t.reset();
	}

	if(user_controlled){
		ledRed		= !ledRed;
		ledGreen	= !ledGreen;
		ledBlue		= !ledBlue;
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
