#include "byzance.h"
#include "ms5637.h"
#include "SHT21_ncleee.h"
#include "DHT.h"


I2C 		i2c(X07,X06);	// initiate I2C
SHT21 		sht(&i2c);		// SHT21
ms5637 		ms(&i2c);		// MS5637
AnalogIn   	light(X05);
AnalogIn   	pt1000(X04);


//initiate AM2302 sensor
//DHT sensor(X10, AM2302);
/*
 * konstanty pro vypocet odporu snimace Rt
 *
 * A - zesileni neinvertujiciho stupne
 * R - ve schematu R4
 * Rt = R*(1 - 4*(p - 0,5)/A)
 */
#define PT1000_A 3.2			//1+R6/R8
#define PT1000_R 1200			//R4


/*
 * konstanty prevod Rt -> t
 * linearizace prevodni tabulky pro Pt1000
 * t = K*Rt + q
 */
#define PT1000_K 0.2616828		//umera
#define PT1000_Q -261.12319		//posun po ose y

Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
int 		rh, temp;
float 		relHumidity, temperature;
int 		userRegister;

void init(){
	pc.baud(115200);		// Set UART baudrate
	i2c.frequency(400000);	// Set I2C frequency
	ms.cmd_reset();			// reset MS5637
}

void loop(){


	/*
	 * reading data from  MS5637
	 * pressure and temperature
	 */
	float t = ms.calcTemp();
	float p = ms.calcPressure();
	float h=-1;
	pc.printf("ms5637: t = %2.2f\t p = %4.f\t h= %2.2f\n", t,p,h);

	/*
	 * reading data from  SHT21
	 * temperature and humidity
	 */
    t = sht.readTemp();
    h = sht.readHumidity();
    p=-1;
    pc.printf("sht21:  t = %2.2f\t p = %4.f\t h= %2.2f\n", t,p,h);
    pc.printf("light = %d\n",32768-light.read_u16());
    static float filtered=0;
    for(uint8_t i=0; i<16; i++){
		float pom = pt1000.read();
		float r = PT1000_R*(1-4*(pom-0.5)/PT1000_A);
		t=PT1000_K*r+PT1000_Q;
		filtered=t*0.2+filtered*0.8;
    }
    pc.printf("pt1000 tf = %f\n",filtered);
    /*
     * reading data from AM2302
     * temperature and humidity

    err = sensor.readData();
	if (err != 0) {
		printf("AM2302: error %i \n",err);
	}else{
		t=sensor.ReadTemperature(CELCIUS);
		h=sensor.ReadHumidity();
		printf("AM2302: t = %2.2f\t p = %4.f\t h= %2.2f\n", t,p,h);
	}*/



    ThisThread::sleep_for(100);
}



