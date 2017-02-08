/*
 * na začátku vždy musí být tento řádek
 */
#include "byzance.h"

/*
 * Test_relays
 *
 */
//osThreadId 							main_thread_id;

// seriovka
Serial pc(SERIAL_TX, SERIAL_RX);

// Rele namapovana na X00, X01, X02 a X03
DigitalOut relay1(X00);
DigitalOut relay2(X01);
DigitalOut relay3(X02);
DigitalOut relay4(X03);



/*
 * Hlavní programová smyčka
 */
int main(int argc, char* argv[]){

	/*
	 * nastavím si baud rychlost sériové linky
	 */
    pc.baud(115200);
    pc.printf("Rele demo\n");


    /*
     * Připojení na Byzance servery.
     */
    Byzance::init();
    Byzance::connect();

    relay1 = 1;
    wait_ms(1000);
    relay2 = 1;
    wait_ms(1000);
    relay3 = 1;
    wait_ms(1000);
    relay4 = 1;



    while(true) {



    	 Thread::wait(100);		// dalsi mereni zase za 100ms

    }

}




