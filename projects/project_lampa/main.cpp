#include "byzance.h"
#include "Dali.h"
#include "ms5637.h"
#include "SHT21_ncleee.h"


#define USE_DALI			1
#define USE_DAC				1
#define USE_RELE			1
#define USE_METEO			1
#define USE_PHOTO_DIODE		1
#define USE_OFFLINE_MODE	0
#define USE_TEST			0
#define BYZANCE_OVER_USB 	1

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
#endif

#if USE_DAC
	PwmOut 			pwm_dac(Y06);
#endif

#if USE_RELE
	DigitalOut 		rele_out(Y07);
#endif

#if USE_PHOTO_DIODE
	AnalogIn 		light_sens(Y19);
#endif

#if USE_DALI
	Dali 			dali(Y02, Y03);
#endif

#if USE_METEO
	float 			h, t, p;
	I2C 			i2c(Y20, Y21);	// data, clk
	SHT21 			sht(&i2c);
	ms5637 			ms(&i2c);
#endif

#if USE_OFFLINE_MODE
	time_t 			time_seconds;
	tm *			time_structure;
	time_t			time_disconnected = 0x7EFFFFFF;	//pozor, je tam E misto F

	void offline_mode_change(bool connected);
#endif

#define	OUTPUT_POWER_LENGTH		((uint8_t) 24)
uint8_t							output_power_array[OUTPUT_POWER_LENGTH];
//uint32_t						disconnected_time = 0;
int32_t							disconnected_threshold = 60;
	/*struct {
		uin8_t		begin_hour;		// From this time is specified light output power valid.
		uin8_t		begin_minute;
		uin8_t		output_power;	// 0 to 100 corresponds to 0-100% of output power.
	};*/

// Prototyp, který bude vybírat, kam se konzole vypisuje
void to_computer(const char* format, ...);


/**
 * Dimming via analog voltage 0-10V interface.
 * Input value from blocko to hardware.
 * Values 0.00 to 1.00 correspond to 0-100% of output power .
 */
#if USE_ANALOG
ANALOG_INPUT(blocko_dimm_an, {
	to_computer("Dimming level analog = %2.0f%% (%4.2f)\n", value * 100, value);

	if((value >= 0.00) || (value <= 1.0)){
		pwm_dac.write(value);
		to_computer("Successfull.\n");
	}
	else {
		to_computer("Invalid input.\n");
	}
});
#endif

/**
 * Dimming via digital DALI interface.
 * Input value from blocko to hardware.
 * Values 0.00 to 1.00 correspond to 0-100% of output power.
 */
#if USE_DALI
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
#endif

/**
 * Switch 230VAC rele On/OFF.
 * Input value from blocko to hardware.
 * Input values are 0 or 1.
 */
#if USE_RELE
DIGITAL_INPUT(blocko_rele, {
	if(value == 0){
		to_computer("Rele = %d\n", (int) 0);
		rele_out = 0;
	} else {
		to_computer("Rele = %d\n", (int) 1);
		rele_out = 1;
	}
});
#endif


// Register output from hardware to blocko
#if USE_PHOTO_DIODE
ANALOG_OUTPUT(blocko_photo_diod);
MESSAGE_OUTPUT(blocko_photo_diod_string, STRING);
#endif

#if USE_METEO
ANALOG_OUTPUT(blocko_temp1);
ANALOG_OUTPUT(blocko_temp2);
ANALOG_OUTPUT(blocko_pressure);
ANALOG_OUTPUT(blocko_humidity);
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

	// Turn lamp on
#if USE_RELE
	rele_out = 1;
	Thread::wait(2000);
#endif


	// Set PWM period to 5kHz
#if USE_DAC
	pwm_dac.period_us(200);
#endif

	// Reset lamp DALI driver
#if USE_DALI
	dali.send(BROADCAST_C, RESET);
	Thread::wait(10);
	dali.send(BROADCAST_C, RESET);
	Thread::wait(10);
	dali.init();
#endif

#if USE_METEO
	i2c.frequency(50000);	// Set I2C frequency
	ms.cmd_reset();	// reset MS5637
#endif

#if USE_OFFLINE_MODE
	set_time(1256729737);  // Set RTC time to Wed, 28 Oct 2009 11:35:37
	Byzance::attach_client_connection_changed(&offline_mode_change);
#endif
}


/**
 * Main loop function.
 */
void loop(){
	Byzance::get_uptime(&uptime);
	to_computer("IP=%s, uptime=%d\n", Byzance::get_ip_address(), uptime);
	Thread::wait(2000);

#if USE_PHOTO_DIODE
	// Photodiode
	photo_diod = light_sens.read()*100.0f;
	sprintf(text_array, "Photodiode: %3.1f%%\n", photo_diod);
	to_computer(text_array);
	blocko_photo_diod(photo_diod);
	Thread::wait(20);
	blocko_photo_diod_string(text_array);
	Thread::wait(20);
#endif

#if USE_METEO
	// Temperature, pressure
	t = ms.calcTemp();
	p = ms.calcPressure();
	blocko_temp1(t);
	Thread::wait(20);
	blocko_pressure(p);
	Thread::wait(20);
	sprintf(text_array, "Temp1=%3.1f. Pressure=%3.1f\n", t, p);
	to_computer(text_array);

	// Temperature, humidity
	t = sht.readTemp();
	h = sht.readHumidity();
	blocko_temp2(t);
	Thread::wait(20);
	blocko_humidity(h);
	Thread::wait(20);
	sprintf(text_array, "Temp2=%3.1f. Humidity=%3.1f\n", t, h);
	to_computer(text_array);

	Thread::wait(5000);
#endif

#if USE_OFFLINE_MODE
	set_time(1256729737);  // Set RTC time to Wed, 28 Oct 2009 11:35:37
	//set_time(0x7FFFFFFF);
	time_seconds = time(NULL);
	to_computer("Time as seconds since January 1, 1970 = %d\n", time_seconds);
	to_computer("Time as a basic string = %s", ctime(&time_seconds));
	/*strftime(text_array, 32, "%I:%M %p\n", localtime(&seconds));
	to_computer(text_array);*/
	to_computer("Hour=%d, minutes=%d\n", time_structure->tm_hour, time_structure->tm_min);

	time_structure = localtime(&time_seconds);


	to_computer("\nValues: %d - %d - %d\n", time_disconnected, time(NULL), disconnected_threshold);
	if(time_disconnected < time(NULL)){
		to_computer("connected = false\n");

		if((time_disconnected + disconnected_threshold) < time(NULL)){
			to_computer("spustit offline mode\n\n\n");
		} else{

		}

	}
#endif


#if USE_TEST
	/*
	// Ask DALI driver for revision and lower range dimming value.
	dali.send(BROADCAST_C, 0x97);
	to_computer("recieve: 0x%02X\n", dali._recieve());
	Thread::wait(2000);

	dali.send(BROADCAST_C, 0xA2);
	to_computer("recieve: 0x%02X\n", dali._recieve());
	Thread::wait(2000);*/


	/*dali.send(BROADCAST_C, QUERY_STATUS);
	dali.re*/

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
#endif
}


#if USE_OFFLINE_MODE
/*
 * Get and save time of disconnection.
 */
void offline_mode_change(bool connected){
	if(connected == false){
		time_disconnected = time(NULL);
		to_computer("offline_mode_change: NOT CONNECTED (%d)\n", time_disconnected);
	}else{
		time_disconnected = 0x7EFFFFFF;	// pozor, je tam E misto F
		to_computer("offline_mode_change: other %d (%d)\n", connected, time_disconnected);
	}
}
#endif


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



