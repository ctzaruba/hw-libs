#include "byzance.h"
#include "Dali.h"
#include "ms5637.h"
#include "SHT21_ncleee.h"

/**
 * This code was was tested at 20.4.2018 with IODA FULL ID 002700363136510236363332.
 * Used meteoshield MN170920 on devkit. External 12V supply, ethernet used, local MQTT borcker.
 * MQTT outputs:
 *  - blocko_photo_diod, blocko_photo_diod_string (photodiode)
 *  - blocko_temp1, blocko_pressure (MS5637 sensor)
 *  - blocko_temp2, blocko_humidity (SHT21 sensor)
 * Author: Viktor
 */

#define USE_METEO			1
#define USE_PHOTO_DIODE		1
#define BYZANCE_OVER_USB 	0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); 	// tx, rx
#endif

// Basic and core variables
uint32_t 			uptime = 0;
char 				text_array[32];

#if USE_PHOTO_DIODE
	float 			photo_diod;
	AnalogIn 		light_sens(X05);
#endif


#if USE_METEO
	float 			h, t, p;
	I2C 			i2c(X07, X06);	// data, clk
	SHT21 			sht(&i2c);
	ms5637 			ms(&i2c);
#endif


// Prototyp, který bude vybírat, kam se konzole vypisuje
void to_computer(const char* format, ...);



// Register output from hardware to blocko, value is 0 to 100% (absolute dark to max light intensity)
#if USE_PHOTO_DIODE
ANALOG_OUTPUT(blocko_photo_diod);
MESSAGE_OUTPUT(blocko_photo_diod_string, STRING);
#endif

#if USE_METEO
ANALOG_OUTPUT(blocko_temp1);		// Value in degrees
ANALOG_OUTPUT(blocko_temp2);		// Value in degrees
ANALOG_OUTPUT(blocko_pressure);		// Value in hPa (atmospheric pressure)
ANALOG_OUTPUT(blocko_humidity);		// Value in % (relative humidity)
#endif


/**
 * Main PRE init function.
 */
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



/**
 * Main init function.
 */
void init(){
	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));


#if USE_METEO
	i2c.frequency(100000);	// Set I2C frequency
	ms.cmd_reset();	// reset MS5637
#endif
}



/**
 * Main loop function.
 */
void loop(){
	Byzance::get_uptime(&uptime);
	to_computer("IP=%s, uptime=%d\n", Byzance::get_ip_address(), uptime);
	ThisThread::sleep_for(2000);

#if USE_PHOTO_DIODE
	// Photodiode
	photo_diod = (0.50 - light_sens.read())*200.0f;
	sprintf(text_array, "Photodiode: %3.1f%%\n", photo_diod);
	to_computer(text_array);
	blocko_photo_diod(photo_diod);
	ThisThread::sleep_for(20);
	blocko_photo_diod_string(text_array);
	ThisThread::sleep_for(20);
#endif

#if USE_METEO
	// Temperature, pressure
	t = ms.calcTemp();
	p = ms.calcPressure();
	blocko_temp1(t);
	ThisThread::sleep_for(20);
	blocko_pressure(p);
	ThisThread::sleep_for(20);
	sprintf(text_array, "Temp1=%3.1f. Pressure=%3.1f\n", t, p);
	to_computer(text_array);

	// Temperature, humidity
	t = sht.readTemp();
	h = sht.readHumidity();
	blocko_temp2(t);
	ThisThread::sleep_for(20);
	blocko_humidity(h);
	ThisThread::sleep_for(20);
	sprintf(text_array, "Temp2=%3.1f. Humidity=%3.1f\n", t, h);
	to_computer(text_array);

	ThisThread::sleep_for(2000);
#endif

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



