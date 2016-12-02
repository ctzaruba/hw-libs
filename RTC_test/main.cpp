/*
 * na začátku vždy musí být tento řádek
 */
#include "byzance.h"

/*
 * RTC_test
 *
 */
//osThreadId 							main_thread_id;

// seriovka
Serial pc(SERIAL_TX, SERIAL_RX);

// cervena ledka
DigitalOut ledRed(LED_RED);



/*
 * Hlavní programová smyčka
 */
int main(int argc, char* argv[]){

	/*
	 * nastavím si baud rychlost sériové linky
	 */
    pc.baud(115200);
    pc.printf("RTC test\n");


    time_t timestamp;
    timestamp = 161666;
    set_time(timestamp);

    pc.printf("Cas nastaven\n");


    /*
     * Připojení na Byzance servery.
     */
    Byzance::init();
    Byzance::connect();



    while(true) {

    pc.printf("Ctu\n");
    time(&timestamp);
    pc.printf("Cas je: %u\n",(unsigned int) timestamp);
    pc.printf("Precteno\n");



    	// pc.printf("RTC test\n");

        Thread::wait(1000);
    }
}
