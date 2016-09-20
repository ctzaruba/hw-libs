#include "mbed.h"
#include "byzance.h"


Serial	pc(SERIAL_TX, SERIAL_RX); // tx, rx


int main(int argc, char* argv[]){

	BYZANCE_UNUSED_ARG(argc);
	BYZANCE_UNUSED_ARG(argv);

	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_DEBUG);

	pc.baud(115200);
	pc.printf("LED Module test\n");


	LedModule::init();				// Init LED modulu.
	LedModule::set_speed(3);		// Nastvuje celkovou rychlost blikani.

	LedModule::set(LED_ID_RED, 	0b10100000);	// Nastav blikaci sekvenci pro RED LEDku.
	LedModule::set(LED_ID_GREEN,1);				// Rozsvit LED a nech ji svitit
	LedModule::set(LED_ID_SYS, 	0b111000);

	pc.printf("1: %d\n", LedModule::get(LED_ID_RED));


	while(true) {
		LedModule::run();
		Thread::wait(20);
	}
}
