#include "byzance.h"

Serial pc(SERIAL_TX, SERIAL_RX);

DigitalOut ledRed(LED_RED);

time_t timestamp;

/*
 * Hlavní programová smyčka
 */
void init(){

	/*
	 * nastavím si baud rychlost sériové linky
	 */
    pc.baud(115200);
    pc.printf("RTC test\n");

    timestamp = 161666;
    set_time(timestamp);

    pc.printf("Cas nastaven\n");
}


void loop(){

    pc.printf("Ctu\n");
    time(&timestamp);
    pc.printf("Cas je: %u\n",(unsigned int) timestamp);
    pc.printf("Precteno\n");

    Thread::wait(1000);
}
