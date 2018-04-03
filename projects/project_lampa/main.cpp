#include "byzance.h"
#include "Dali.h"
#include "ms5637.h"
#include "SHT21_ncleee.h"

#define BYZANCE_OVER_USB 1

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

uint32_t 	uptime = 0;
float 		photo_diod;
char 		pole[32];

PwmOut 		pwm(Y06);
DigitalOut 	rele(Y07);
AnalogIn 	light_sens(Y19);
Dali 		dali(Y02, Y03);
I2C 		i2c(Y20, Y21);	// data, clk
SHT21 		sht(&i2c, 50000);
ms5637 		ms(Y20, Y21, 50000);	// data, clk


// Prototyp, který bude vybírat, kam se konzole vypisuje
void to_computer(const char* format, ...);

/**
 * Dimming via analog voltage 0-10V interface.
 * Input value from blocko to hardware.
 * Values 0.00 to 1.00 correspond to 0-100% of output power .
 */
ANALOG_INPUT(blocko_dimm_an, {
	to_computer("Dimming level analog = %2.0f%% (%4.2f)\n", value * 100, value);

	if((value >= 0.00) || (value <= 1.0)){
		pwm.write(value);
		to_computer("Successfull.\n");
	}
	else {
		to_computer("Invalid input.\n");
	}
});

/**
 * Dimming via digital DALI interface.
 * Input value from blocko to hardware.
 * Values 0.00 to 1.00 correspond to 0-100% of output power.
 */
ANALOG_INPUT(blocko_dimm_dali, {
	//int my_val =  (int)(value *255.0);					// Dimming 0-100% in range 0-255.
	int my_val =  (int)(160 + value * (float)(245 - 160));	// Dimming 0-100% in range 160-245 (Meanwell LED driver).

	to_computer("Dimming level DALI = %d (%4.2f)\n", my_val, value);

	if((my_val >= 0) || (my_val <= 255)){
		dali.send(BROADCAST_DP, my_val);
		to_computer("Successfull.\n");
	}
	else {
		to_computer("Invalid input.\n");
	}
});


/**
 * Switch 230VAC rele On/OFF.
 * Input value from blocko to hardware.
 * Input values are 0 or 1.
 */
DIGITAL_INPUT(blocko_rele, {
	if(value == 0){
		to_computer("Rele = %d\n", (int) 0);
		rele = 0;
	} else {
		to_computer("Rele = %d\n", (int) 1);
		rele = 1;
	}
});

ANALOG_OUTPUT(blocko_photo_diod);
MESSAGE_OUTPUT(blocko_photo_diod_string, STRING);
ANALOG_OUTPUT(blocko_temp1);
ANALOG_OUTPUT(blocko_temp2);
ANALOG_OUTPUT(blocko_pressure);
ANALOG_OUTPUT(blocko_humidity);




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

	// Turn lamp on
	rele = 1;
	Thread::wait(2000);

	// Set PWM period
	pwm.period(0.0002f);      // 5kHz


	dali.send(BROADCAST_C, RESET);
	Thread::wait(10);
	dali.send(BROADCAST_C, RESET);
	Thread::wait(10);
	dali.init();

	// Meteo
	ms.cmd_reset();	// reset MS5637
}

void loop(){
	Byzance::get_uptime(&uptime);
	to_computer("IP=%s, uptime=%d\n", Byzance::get_ip_address(), uptime);

	photo_diod = light_sens.read()*100.0f;
	sprintf(pole, "Photodiode: %3.1f%%\n", photo_diod);
	to_computer(pole);
	blocko_photo_diod(photo_diod);
	Thread::wait(20);
	blocko_photo_diod_string(pole);
	Thread::wait(20);

	// meteo
	float t = ms.calcTemp();
	float p = ms.calcPressure();
	blocko_temp1(t);
	Thread::wait(20);
	blocko_pressure(p);
	Thread::wait(20);
	sprintf(pole, "Temp1=%3.1f. Pressure=%3.1f\n", t, p);
	to_computer(pole);


	t = sht.readTemp();
	float h = sht.readHumidity();
	blocko_temp2(t);
	Thread::wait(20);
	blocko_humidity(h);
	Thread::wait(20);
	sprintf(pole, "Temp2=%3.1f. Humidity=%3.1f\n", t, h);
	to_computer(pole);
	Thread::wait(5000);


	/*to_computer("ON..\n");
	dali.send(BROADCAST_C, ON_C);
	Thread::wait(250);
	to_computer("Off..\n\n");
	dali.send(BROADCAST_C, OFF_C);
	Thread::wait(5000);*/

	/*static float f = 0;

	pwm.write(f);
	if(f < 0.05){
		Thread::wait(2000);
	}
	f += 0.1;
	Thread::wait(1000);

	if (f > 1.0){
		f = 0;
		Thread::wait(2000);
	}*/

	//rele = 1;

	// meteo TESTY
	/*float t = ms.calcTemp();
	float p = ms.calcPressure();
	float h=-1;
	to_computer("ms5637: t = %2.2f\t p = %4.f\t h= %2.2f\n", t,p,h);



	t = sht.readTemp();
	h = sht.readHumidity();
	p=-1;
	to_computer("sht21:  t = %2.2f\t p = %4.f\t h= %2.2f\n", t,p,h);*/

	/*rele = 1;
	Thread::wait(500);
	rele = 0;
	Thread::wait(2000);*/

	/*Thread::wait(2000);
	to_computer("percentage: %3.3f%%\n", light_sens.read()*100.0f);
	to_computer("normalized: 0x%04X \n", light_sens.read_u16());

	rele = 0;
	Thread::wait(2000);
	to_computer("percentage: %3.3f%%\n", light_sens.read()*100.0f);
	to_computer("normalized: 0x%04X \n", light_sens.read_u16());*/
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



