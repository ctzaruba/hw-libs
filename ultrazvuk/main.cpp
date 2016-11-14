/*
 * na začátku vždy musí být tento řádek
 */
#include "byzance.h"

/*
 * ULTRAZVUK DEMO
 *
 * PRIPOJENI:
 * GND	-> GND
 * VCC	-> 5V0 (!!!)
 * TRIG	-> X14
 * ECHO	-> X15
 */

// seriovka
Serial pc(SERIAL_TX, SERIAL_RX);

// spousteci puls pro ultrazvuk
DigitalOut trigger(X14);

// echo puls pro ultrazvuk
DigitalIn echo(X15);

// cervena ledka
DigitalOut ledRed(LED_RED);

// generovany 5 mikrosekundový trigger puls kazdych 200ms
void trigger_callback() {
    trigger = 1;
    wait_us(5);
    trigger = 0;
    ledRed =! ledRed;
}

/*
 * Hlavní programová smyčka
 */
int main(int argc, char* argv[]){

	/*
	 * nastavím si baud rychlost sériové linky
	 */
    pc.baud(115200);

    // meri cas
    Timer timer;

	int distance;

    // generuje pulsy v preruseni
    Ticker ticker;
    ticker.attach(&trigger_callback, 0.2); // the address of the function to be attached (flip) and the interval (1 seconds)

    /*
     * Připojení na Byzance servery.
     */
    Byzance::init();
    Byzance::connect();

    while(true) {

        while (!echo) {}
        timer.start();

        while (echo) {}
        timer.stop();

        // pc.printf("Perioda byla %u us\n", timer.read_us());

        distance = timer.read_us()/58.31;

        pc.printf("Vzdalenost = %u cm\n", distance);

        timer.reset();

        Thread::wait(10);
    }
}
