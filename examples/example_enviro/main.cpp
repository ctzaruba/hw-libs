#include "byzance.h"

#include "MHZ19B.h"
#include "LDRSensor.h"
#include "RCWL0516.h"
#include "ms5637.h"
#include "SHT21_ncleee.h"

I2C 		i2c(X07,X06);	// initiate I2C
SHT21 		sht(&i2c);		// SHT21
ms5637 		ms(&i2c);		// MS5637
MHZ19B co2(Y17,Y02);
RCWL0516 mot(Y18,Y03);
LDRSensor ldr(Y19);

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

uint32_t tmp32 = 0;

ANALOG_OUTPUT(test_out);
/*
 * Prototyp, který bude vybírat, kam se konzole vypisuje
 */
void to_computer(const char* format, ...);


// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
void pre_init(){

	#if BYZANCE_OVER_USB
		ByzanceLogger::init(&usb);
	#else
		ByzanceLogger::init(&pc);
		pc.baud(115200);
	#endif

	ByzanceLogger::set_level(DEBUG_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);
}

void init(){

	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
	ms.cmd_reset();
}

//AnalogIn ldr(X04);



void loop(){

	#if BYZANCE_OVER_USB
		to_computer("running over USB\n");
	#else
		to_computer("running over SERIAL\n");
	#endif

	to_computer("ip=%s\n", Byzance::get_ip_address());

	Byzance::get_uptime(&tmp32);
	to_computer("uptime=%d\n", tmp32);
	float co2_ppm = co2.get_ppm();
	float e = ldr.get_lux();
	float mot_percent = mot.get_motion();

	/*
	 * reading data from  MS5637
	 * pressure and temperature

	float t = ms.calcTemp();
	float p = ms.calcPressure();
	float h=-1;
	to_computer("ms5637: t = %2.2f\t p = %4.f\t h= %2.2f\n", t,p,h);
*/
	/*
	 * reading data from  SHT21
	 * temperature and humidity
	 */
	float t = sht.readTemp();
	float h = sht.readHumidity();
	float p = ms.calcPressure();

	to_computer("t = %.2f degC\th = %2.2f \%\tco2 = %.2f ppm\tE = %.1f lux\t motion = %2.1f \%\tp = %f mB\n",t,h,co2_ppm, e, mot_percent*100,p);
	Console::info("t = %.2f degC\th = %2.2f \%\tco2 = %.2f ppm\tE = %.1f lux\t motion = %2.1f \%\tp = %f mB\n",t,h,co2_ppm, e, mot_percent*100,p);

	Thread::wait(500);
}

void to_computer(const char* format, ...){

	char buffer[256];

	va_list arg;
	va_start (arg, format);
	vsnprintf(buffer, 256, format, arg);
	va_end (arg);

	#if BYZANCE_OVER_USB
		usb.printf(buffer);
	#else
		pc.printf(buffer);
	#endif

}



