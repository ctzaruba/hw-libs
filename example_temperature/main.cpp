#include "byzance.h"
#include "ms5637.h"
#include "SHT21_ncleee.h"
#include "DHT.h"

//initiate I2C for SHT21
I2C i2c(X13,X15);
SHT21 sht(&i2c);

//initiate I2C for MS5637
ms5637 ms(X13, X15);

//initiate AM2302 sensor
DHT sensor(X10, AM2302);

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
	usb.printf("Version = %c%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
	usb.printf("Waiting for init...\n");
	usb.printf("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
#else
    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Version = %c%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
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

    /*
     * reading data from AM2302
     * temperature and humidity
     */
    err = sensor.readData();
	if (err != 0) {
		printf("AM2302: error %i \n",err);
	}else{
		t=sensor.ReadTemperature(CELCIUS);
		h=sensor.ReadHumidity();
		printf("AM2302: t = %2.2f\t p = %4.f\t h= %2.2f\n", t,p,h);
	}



    Thread::wait(2000);
}



