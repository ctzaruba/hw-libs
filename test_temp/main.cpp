/*
 * na začátku vždy musí být tento řádek
 */
#include "byzance.h"

#include "ms5637.h"
#include "DHT.h"

/*
 * Test_temp shield
 *
 */

// seriovka
Serial pc(SERIAL_TX, SERIAL_RX);

// Senzor tlaku MS5637 (I2C komunikace)
ms5637 ms(X13, X15);

/* Senzor SHT21 (PWM vystup)
 //DigitalOut 	sht21th(X08); // prepinani teplota(log0)/vlhkost(log1)
 //InterruptIn sht21data(X07);
 */

/* Senzor Pt1000 (ADC in)
 AnalogIn Pt1000(X05);
 */

/* Senzor teploty AM2302 (1Wire komunikace)
 DHT d (X10, AM2302);
 */



/**
 * Hlavní programová smyčka
 */
int main(int argc, char* argv[]) {

	/*
	 * Nastavím si baud rychlost sériové linky
	 */
	pc.baud(115200);
	pc.printf("Temp demo\n");

	/*
	 * Připojení na Byzance servery.
	 */
	Byzance::init();
	Byzance::connect();


	/* DHT demo

	 wait(1);// wait for DHT ready
	 int err;

	 while (1) {

	 pc.printf("\nReading...\n");
	 err = d.readData();


	 pc.printf("\n\rData0 = 0x%2x ", d.read0());
	 pc.printf("Data1 = 0x%2x ", d.read1());
	 pc.printf("Data2 = 0x%2x ", d.read2());
	 pc.printf("Data3 = 0x%2x ", d.read3());
	 pc.printf("Data4 = 0x%2x \n\r", d.read4());


	 if (err == 0) {
	 pc.printf("Temperature is %4.1f C \r\n",d.ReadTemperature());
	 pc.printf("Humidity is %4.1f \r\n", d.ReadHumidity());
	 } else
	 pc.printf("\r\nErr %i \n", err);


	 Thread::wait(3000);		// dalsi mereni zase za 3s

	 }
	 */


	// Inicializace MS5637 (reset a nacteni kalibracnich koeficientu z PROM)
	ms.init();

	// DEBUG, kontrola koeficientu
	uint16_t *pole = ms.getCoefs();
	for (int i = 0; i < 7; i++) {
		pc.printf("Koef %d je %d\n\r", i, pole[i]);
	}


	// Infinite loop
	while (1) {


		// vymyslet jake parametry se budou predavat, asi teplota/tlak a rozliseni, tzn. 2 parametry
		uint32_t D1 = ms.getADC(MS5637_CMD_ADC_D1);
		//pc.printf("Tlak je %d \n\r", D1);
		uint32_t D2 = ms.getADC(MS5637_CMD_ADC_D2);
		//pc.printf("Teplota je %d \n\r", D2);

		// Vypocet teploty
		int32_t dT = D2-pole[5]*256;
		float temp = (2000 + dT *((float)pole[6]/8388608))/100;
		pc.printf("Teplota je %.2f C\n\n\r", temp);


		// Vypocet tlaku kompenzovaneho na teplotu
		int64_t p_off = (int64_t)pole[2]*131072+(int64_t)(pole[4]*dT)/64;
		int64_t p_sens = (int64_t)(pole[1]*65536)+(int64_t)(pole[3]*dT)/128;
		float pressure = (((float)D1*p_sens/2097152-p_off)/3276800)/100;


		pc.printf("Tlak je %.2f mbar\n\n\r", pressure);

		Thread::wait(1000);		// dalsi mereni zase za 100ms

	}

}






