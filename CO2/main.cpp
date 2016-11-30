/*
 * na začátku vždy musí být tento řádek
 */
#include "byzance.h"

/*
 * CO2 senzor DEMO
 *
 * PRIPOJENI:
 * GND	-> GND
 * VCC	-> 5V0 nebo 3V3 (dle propojky na desce)
 * PWM	-> X07
 *
 * Senzor ma 3 minuty Preheat time behem ktereho nemeri spolehliva data
 *
 *
 */

// seriovka
Serial pc(SERIAL_TX, SERIAL_RX);

// PWM vystup senzoru MH-Z19
InterruptIn senzor(X07);

// cervena ledka
DigitalOut ledRed(LED_RED);

// meri cas
Timer *timer;

// cas v ms
int ms;

// koncentrace CO2 v parts per million
int ppm;


/*
 * Spusteni casovace pri nabezne hrane signalu
 */
void function_rise(void){

	timer->start();
}

/*
 * Zastaveni casovace pri sestupne hrane, ulozeni casu logicke 1
 */
void function_fall(void){

	timer->stop();
	ms = timer->read_ms();
	timer->reset();
}


/*
 * Hlavní programová smyčka
 */
int main(int argc, char* argv[]){

	/*
	 * nastavím si baud rychlost sériové linky
	 */
    pc.baud(115200);
    pc.printf("CO2 sensor demo\n");

    timer = new Timer();

    senzor.rise(&function_rise);
    senzor.fall(&function_fall);


    /*
     * Připojení na Byzance servery.
     */
    Byzance::init();
    Byzance::connect();

    while(true) {

    	if(ms){
    		// prepocitani casu na ppm dle rovnice Cppm = 5000*(T_H - 2)/(T_H + T_L - 4)
    		// T_H = cas log.1, T_L = cas log.0, T_H+T_L je dle vyrobce 1004 ms +/- 5%
    		ppm = (5*ms)-2;
    		pc.printf("CO2 concentration is %d ppm\n", ppm);
    		ms = 0;
    	}


        Thread::wait(10);
    }
}
