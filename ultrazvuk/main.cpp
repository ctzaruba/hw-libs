/*
 * na začátku vždy musí být tento řádek
 */
#include "byzance.h"

/*
 * inicializuju si sériovou linku
 */
Serial pc(SERIAL_TX, SERIAL_RX);

/*
 * Hlavní programová smyčka
 */
int main(int argc, char* argv[]){

	/*
	 * nastavím si baud rychlost sériové linky
	 */
    pc.baud(115200);

    /*
     * Připojení na Byzance servery.
     */
    Byzance::init();
    Byzance::connect();


    /*
     * běh programu
     */
    while(true) {


        Thread::wait(100);
    }
}
