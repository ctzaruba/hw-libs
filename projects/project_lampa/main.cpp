#include "byzance.h"
#include "Dali.h"
#include "ms5637.h"
#include "SHT21_ncleee.h"

#define USE_DALI					1			// DALI interface
#define USE_ANALOG				1			// Analog output 0-10V
#define USE_RELAY					1			// 230V relay
#define USE_METEO					1			// Meteo shield
#define USE_PHOTO_DIODE		1			//LED module
#define USE_OFFLINE_MODE	1			//Using the device offline
#define BYZANCE_OVER_USB 	1			//Is it connected to usb?

// Selecting the serial port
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
	AnalogIn 		light_sens(Y19);
#endif

#if USE_ANALOG
	PwmOut 			pwm_dac(Y06);
#endif

#if USE_RELAY
	DigitalOut 		rele_out(Y13);
#endif

#if USE_DALI
	Dali 			dali(Y08, Y07);

	int dali_min = 0;
	int dali_max = 0;
#endif

#if USE_METEO
	float 			h, t, p;
	I2C 			i2c(Y20, Y21);	// data, clk
	SHT21 			sht(&i2c);
	ms5637 			ms(&i2c);
#endif

#if USE_OFFLINE_MODE
	time_t 		timestamp;
	struct		tm * ptm;
#endif

/**
*Function to write in the console
*/
void to_computer(const char* format, ...);

/**
*Funcions to change the analog and Dali values
*/
void set_val_analog(float val);
void set_val_dali(float val);

/**
*Funcions to get the max and min values from Dali driver
*/
#if USE_DALI
void get_dali_max_min();
#endif

/**
 * Dimming via analog voltage 0-10V interface.
 * Input value from blocko to hardware.
 * Values 0.00 to 1.00 correspond to 0-100% of output power .
 */
#if USE_ANALOG
ANALOG_INPUT(blocko_dimm_an, {
	set_val_analog(value);
});
#endif

/**
 * Dimming via digital DALI interface.
 * Input value from blocko to hardware.
 * Values Min val to Max val correspond to 0-100% of output power.
 * Min and Max val can be different for different drivers, exaple: 100-250
 */
#if USE_DALI
ANALOG_INPUT(blocko_dimm_dali, {
		set_val_dali(value);
});

DIGITAL_INPUT(blocko_get_dali_max_min,{get_dali_max_min();});
ANALOG_OUTPUT(blocko_dali_max);
ANALOG_OUTPUT(blocko_dali_min);
#endif

/**
 * Switch 230VAC rele On/OFF.
 * Input value from blocko to hardware.
 * Input values are 0 or 1.
 */
#if USE_RELAY
DIGITAL_INPUT(blocko_rele, {
	if(value == 0){
		to_computer("Setting relay state to = %d\n", (int) 0);
		rele_out = 0;
	} else {
		to_computer("Setting relay state to = %d\n", (int) 1);
		rele_out = 1;
	}
});
#endif


/**
* Register output from hardware to blocko
*/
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
 * pre init function.
 * to start serial connection and set the debug  level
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
 * Init function.
 * Initialize variables and interfaces.
 */

void init(){
	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

	// Turn lamp on
#if USE_RELAY
	rele_out = 1;
	ThisThread::sleep_for(2000);
#endif


	// Set PWM period to 5kHz
#if USE_ANALOG
	pwm_dac.period_us(200);
#endif

	// Reset lamp DALI driver
#if USE_DALI
	dali.send(BROADCAST_C, RESET);
	ThisThread::sleep_for(10);
	dali.send(BROADCAST_C, RESET);
	ThisThread::sleep_for(10);
	dali.init();

	/*
	 * Each driver is different - request minimum and maximum diming level
	 * http://www.rayzig.com/manual/rayzig.html?DALIcommands.html
	 */

	ThisThread::sleep_for(1000);
	// request min level
	dali.send(BROADCAST_C, 0xA2);
	dali_min = dali.recieve();
	// wait after receive
	ThisThread::sleep_for(100);
	// request max level
	dali.send(BROADCAST_C, 0xA1);
	dali_max = dali.recieve();
#endif

#if USE_METEO
	i2c.frequency(50000);	// Set I2C frequency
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
	photo_diod = light_sens.read()*100.0f;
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
	ThisThread::sleep_for(5000);
#endif

#if USE_OFFLINE_MODE

	// client is not connected -> use offline mode
	if(!Byzance::is_connected_client()){
		to_computer("***** offline mode *****\n");

		// get current time from RTC
		time(&timestamp);
		to_computer("timestamp = %u\n", (unsigned int)timestamp);

		/*
		 * 946684800
		 * Is equivalent to:
		 * 01/01/2000 @ 12:00am (UTC)
		*/
		// invalid timestamp
		if(timestamp<946684800){

			to_computer("***** offline and invalid timestamp -> light is enabled *****\n");

			rele_out = 1;
			set_val_analog(1.0);
			set_val_dali(1.0);

		// known and probably valid timestamp
		} else {
			// convert to tm struct
			ptm = gmtime (&timestamp);

			to_computer("time = %2d:%02d\n", ptm->tm_hour, ptm->tm_min);

			// if time is between 6:00 - 18:00 -> day mode (lamp disabled)
			if((ptm->tm_hour>6)&&(ptm->tm_hour<18)){
				to_computer("***** offline day mode -> light is disabled *****\n");

				rele_out = 0;
				set_val_analog(0.0);
				set_val_dali(0.0);

			// otherwise night mode (lamp enabled)
			} else {
				to_computer("***** offline night mode -> light is enabled *****\n");

				rele_out = 1;
				set_val_analog(1.0);
				set_val_dali(1.0);
			}
		}

	} else {
		to_computer("***** online mode *****\n");
	}

#endif

}

/**
 * Dimming via analog voltage 0-10V interface.
 * Input value from blocko to hardware.
 * Values 0.00 to 1.00 correspond to 0-100% of output power .
 */
#if USE_ANALOG
void set_val_analog(float val){

	to_computer("Dimming level to analog itf from Blocko = %2.0f%% (%4.2f)\n", val * 100, val);

	if((val >= 0.00) || (val <= 1.0)){
		pwm_dac.write(val);
		to_computer("Diming to analog set successfully.\n");
	} else {
		to_computer("Diming to analog - invalid input.\n");
	}
}
#endif

/**
 * Dimming via digital DALI interface.
 * Input value from blocko to hardware.
 * Values Min val to Max val correspond to 0-100% of output power.
 * Min and Max val can be different for different drivers, exaple: 100-250
 */
#if USE_DALI
void set_val_dali(float val){

	to_computer("Dali max value:%d \n",dali_max);
	to_computer("Dali min value:%d \n",dali_min);

	int my_val = val;

	to_computer("Dimming level to DALI interface from Blocko = %d\n", my_val);

	if((my_val >= 0) || (my_val <= 255)){
		dali.send(BROADCAST_DP, my_val);
		to_computer("Diming to DALI set successfully.\n");
	} else {
		to_computer("Diming to DALI - invalid input.\n");
	}
}
/**
 * Getter for max and min values .
 * if driver is absent or not responding the values will be -1
 *
 */
void get_dali_max_min(){

	blocko_dali_max(dali_max);
	to_computer("Dali max value:%d \n",dali_max);
	blocko_dali_min(dali_min);
	to_computer("Dali min value:%d \n",dali_min);
	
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
