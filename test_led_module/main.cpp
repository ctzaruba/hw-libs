#include "byzance.h"

Serial	pc(SERIAL_TX, SERIAL_RX); // tx, rx

DigitalOut ledRed(LED_RED);
DigitalOut ledGreen(LED_GREEN);
DigitalOut ledBlue(LED_BLUE);

void init(){

	pc.baud(115200);
	pc.printf("LED Module test\n");

	Byzance::led_module(false);
}

void loop() {
	ledRed		= !ledRed;
	ledGreen	= !ledGreen;
	ledBlue		= !ledBlue;

	Thread::wait(1000);
}
