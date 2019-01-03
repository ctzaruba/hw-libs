#include "byzance.h"

#include "MHZ19B.h"
#include "LDRSensor.h"
#include "RCWL0516.h"
#include "ms5637.h"
#include "SHT21_ncleee.h"
#include "NoiseMeter.h"

#define USE_BLOCKO 1

EventQueue queue;

I2C 		i2c(X07,X06);	// initiate I2C
SHT21 		sht(&i2c);		// SHT21
ms5637 		ms(&i2c);		// MS5637
MHZ19B co2(X03);
RCWL0516 mot(X02,&queue);
LDRSensor ldr(X04);
NoiseMeter mic(X00);

#define BYZANCE_OVER_USB 0	//possible to disable permanent outputs

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

uint32_t tmp32 = 0;


MESSAGE_OUTPUT(blocko_output,STRING,FLOAT);

/*
ANALOG_OUTPUT(blocko_temperature);	//in deg C
ANALOG_OUTPUT(blocko_humidity);		//in %
ANALOG_OUTPUT(blocko_pressure);		//in mBar
ANALOG_OUTPUT(blocko_co2);			//in ppm
ANALOG_OUTPUT(blocko_motion);		//in %
ANALOG_OUTPUT(blocko_light);		//in lux
ANALOG_OUTPUT(blocko_noise);		//in dB
*/

/*
 * Prototyp, který bude vybírat, kam se konzole vypisuje
 */
void to_computer(const char* format, ...);

float lux_filtered;
#define LDR_FILTER_COEFF 0.995

void update_lux(){
	static bool first_run = 1;
	if(first_run){
		lux_filtered = ldr.get_lux();
		first_run = 0;
	}
	lux_filtered = ldr.get_lux()*(1-LDR_FILTER_COEFF) + LDR_FILTER_COEFF*lux_filtered;

}

void send_values(){
	Byzance::get_uptime(&tmp32);
	to_computer("uptime=%d\n", tmp32);
	to_computer("ip=%s\n", Byzance::get_ip_address());

	//get values from sensors
	float co2_ppm = co2.get_ppm();
	float e = ldr.get_lux();
	float mot_percent = mot.get_motion()*100;
	float t = sht.readTemp();
	float h = sht.readHumidity();
	float p = ms.calcPressure();
	float noise = mic.get_level();

#if USE_BLOCKO
	//send values to blocko
	if(t > -60.0  && t < 80.0 ){
		blocko_output("temperature",t);
	}else{
		Console::error("temperature error\n");
	}

	if(h >= 0.0 && h <= 100.0){
		blocko_output("humidity",h);
	}else{
		Console::error("humidity error\n");
	}

	if(p > 0.0 && p <= 1500.0){
		blocko_output("pressure",p);
	}else{
		Console::error("pressure error\n");
	}

	if(mot_percent >= 0.0 && mot_percent <= 100.0){
		blocko_output("motion",mot_percent);
	}else{
		Console::error("mot_percent error\n");
	}

	if(co2_ppm > 0 && co2_ppm <= 2000.0){
		blocko_output("co2",co2_ppm);
	}else{
		Console::error("CO2 sensor error\n");
	}

	if(lux_filtered >= 0.0){
		blocko_output("light",lux_filtered);
	}else{
		Console::error("light detector error\n");
	}

	if(noise > 0.0 && noise < 120.0){
		blocko_output("noise",noise);
	}else{
		Console::error("noise detector error\n");
	}
#endif

	//print values to Console and to computer
	to_computer("t = %.2f degC\th = %2.2f \%\tco2 = %.2f ppm\tE = %.1f lux\t motion = %2.1f \%\tp = %f mB\tnoise = %f dB\n",t,h,co2_ppm, e, mot_percent,p,noise);
	Console::info("t = %.2f degC\th = %2.2f \%\tco2 = %.2f ppm\tE = %.1f lux\t motion = %2.1f \%\tp = %f mB\n",t,h,co2_ppm, e, mot_percent,p);
}

// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
void pre_init(){
	//Byzance::led_module(false);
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

	queue.call_every(200,update_lux);
	queue.call_every(20,callback(&mic,&NoiseMeter::loop));
	queue.call_every(5000,send_values);

	ms.cmd_reset();
}

void loop(){

	queue.dispatch_forever();

	ThisThread::sleep_for(500);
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



