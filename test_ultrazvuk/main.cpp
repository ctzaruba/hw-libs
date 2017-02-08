/*
 * na začátku vždy musí být tento řádek
 */
#include "byzance.h"

/*
 * Test_ultrazvuk
 * napajeni MUSI byt +5V0, na +3V3 to nefunguje
 */
//osThreadId 							main_thread_id;

// seriovka
Serial pc(SERIAL_TX, SERIAL_RX);

// ultrazvuk TRIG na X06
DigitalOut trig(X06);

// ultrazvuk ECHO na X04 (jsou tam pripadne i timery T3CH3, T1CH2N)
DigitalIn echo(X04);

// timer
Timer timer;

// cas pulzu v us
int us;
// vzdalenost v cm
int distance_cm;


int getDistance(void);


/*
 * Hlavní programová smyčka
 */
int main(int argc, char* argv[]){

	/*
	 * nastavím si baud rychlost sériové linky
	 */
    pc.baud(115200);
    pc.printf("Ultrazvuk demo\n");


    /*
     * Připojení na Byzance servery.
     */
    Byzance::init();
    Byzance::connect();






    while(true) {

    	distance_cm = getDistance();

    	 if(distance_cm > 400 || distance_cm < 1){
    		 pc.printf("Out of range\n");
    	 }
    	 else{
    		 pc.printf("Distance = %d cm\n", distance_cm);
    	 }

    	 Thread::wait(100);		// dalsi mereni zase za 100ms

    }

}


/**
 * Vysle 10us pulz na TRIG a meri sirku pulzu vracenou na ECHO
 * @param	none
 * @return	prepocitana vzdalenost v cm
 *
 */
int getDistance(void){

    timer.reset();			// casovac resetujeme
    trig = 1;   			// TRIG nastavim na 1
    wait_us(10); 			// pockam 10us (viz datasheet)
    trig = 0;   			// TRIG na 0

    while(!echo); 			// cekame na ECHO pulz
    timer.start();			// spustime timer
    while(echo);			// pocitame doby trvani pulzu
    timer.stop();			// stopneme timer
    us = timer.read_us();	// zjistime cas pulzu

    return us/58;  			// prepocet na vzdalenost v cm

  }



