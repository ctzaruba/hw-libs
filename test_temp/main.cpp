/*
 * na začátku vždy musí být tento řádek
 */
#include "byzance.h"

/*
 * Test_temp shield
 *
 */
//osThreadId 							main_thread_id;

// seriovka
Serial pc(SERIAL_TX, SERIAL_RX);

// timer
Timer timer;


// Senzor SHT21 (PWM vystup)
DigitalOut 	sht21th(X08); // prepinani teplota(log0)/vlhkost(log1)
InterruptIn sht21data(X07);

// Senzor Pt1000 (ADC in)
//AnalogIn Pt1000(X05);  BUG, nelze na DEVICE

// Senzor DHT11/AM2302 (1wire komunikace)
DigitalOut dht11(X10);


// Senzor tlaku MS5637 (I2C komunikace)





/*
 * Hlavní programová smyčka
 */
int main(int argc, char* argv[]){

	/*
	 * nastavím si baud rychlost sériové linky
	 */
    pc.baud(115200);
    pc.printf("Temp demo\n");


    /*
     * Připojení na Byzance servery.
     */
    Byzance::init();
    Byzance::connect();






    while(true) {


    	 Thread::wait(100);		// dalsi mereni zase za 100ms

    }

}




