#include "byzance.h"

Serial pc(SERIAL_TX, SERIAL_RX);

// for more informations use https://www.unixtimestamp.com/
time_t timestamp;

void init(){

	/*
	 * nastavím si baud rychlost sériové linky
	 */
    pc.baud(115200);
    pc.printf("RTC test\n");

    timestamp = 1234567890;
    set_time(timestamp);

    pc.printf("Time set; timestamp = %u\n", (unsigned int) timestamp);
}


void loop(){

    pc.printf("Reading time...\n");
    time(&timestamp);
    pc.printf("Current timestamp = %u\n", (unsigned int) timestamp);

    ThisThread::sleep_for(1000);
}
