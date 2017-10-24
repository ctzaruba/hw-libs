#include "byzance.h"
#include "ms5637.h"
#include "SHT21_ncleee.h"
#include "DHT.h"

//initiate I2C for SHT21
I2C i2c(X07,X06);
SHT21 sht(&i2c);
AnalogIn   light(X05);
AnalogIn   pt1000(X04);
//initiate I2C for MS5637
ms5637 ms(X07,X06);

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


int err;
#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

int rh, temp;
//int error;
float relHumidity, temperature;
int userRegister;
// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
void pre_init(){

	Byzance::led_module(false);
#if BYZANCE_OVER_USB
	ByzanceLogger::init(&usb);
#else
	ByzanceLogger::init(&pc);
	pc.baud(115200);
#endif
	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);
}

void init(){

#if BYZANCE_OVER_USB
	usb.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	usb.printf("Waiting for init...\n");
	usb.printf("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
#else
    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Waiting for init...\n");
	pc.printf("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
#endif

	ms.cmd_reset();	// reset MS5637
}

void loop(){
	/*
	 * reading data from  MS5637
	 * pressure and temperature
	 */
	float t = ms.calcTemp();
	float p = ms.calcPressure();
	float h=-1;
	printf("ms5637: t = %2.2f\t p = %4.f\t h= %2.2f\n", t,p,h);

	/*
	 * reading data from  SHT21
	 * temperature and humidity
	 */
    t = sht.readTemp();
    h = sht.readHumidity();
    p=-1;
    printf("sht21:  t = %2.2f\t p = %4.f\t h= %2.2f\n", t,p,h);
    printf("light = %d\n",32768-light.read_u16());
    static float filtered=0;
    for(uint8_t i=0; i<16; i++){
		float pom = pt1000.read();
		float r = PT1000_R*(1-4*(pom-0.5)/PT1000_A);
		t=PT1000_K*r+PT1000_Q;
		filtered=t*0.2+filtered*0.8;
    }
    printf("pt1000 tf = %f\n",filtered);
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



    Thread::wait(100);
}



