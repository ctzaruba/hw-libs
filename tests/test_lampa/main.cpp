#include "byzance.h"
#include "Dali.h"
#include "ms5637.h"
#include "SHT21_ncleee.h"

#define BYZANCE_OVER_USB 	1

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); 	// tx, rx
#endif

// DALI output
Dali 			dali(Y08, Y07);
// PWM output
PwmOut 			pwm_dac(Y06);

// light sensing
AnalogIn 		light_sens(Y19);

// rellay
DigitalOut 		rele_out(Y13);

// meteo
float 			h, t, p;
I2C 			i2c(Y20, Y21);	// data, clk
SHT21 			sht(&i2c);
ms5637 			ms(&i2c);

int dali_min = 0;
int dali_max = 0;

void set_val_analog(float val);
void set_val_dali(float val);
void to_computer(const char* format, ...);
void meteo_info();
void light_info();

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

	to_computer("initializing DALI interface\n");

	// Reset lamp DALI driver
	dali.send(BROADCAST_C, RESET);
	ThisThread::sleep_for(10);
	dali.send(BROADCAST_C, RESET);
	ThisThread::sleep_for(10);
	dali.init();

	pwm_dac.period_us(200);

	i2c.frequency(50000);	// Set I2C frequency
	ms.cmd_reset();			// reset MS5637

	// 5x cvakne
	for(uint32_t i = 0; i<5; i++){
		to_computer("relay switching\n");
		rele_out = 1;
		ThisThread::sleep_for(300);
		rele_out = 0;
		ThisThread::sleep_for(300);
	}

	// rele zustane zapnuto
	rele_out = 1;

	/*
	 * Each driver is different - request minimum and maximum diming level
	 * http://www.rayzig.com/manual/rayzig.html?DALIcommands.html
	 */

	// wait needed after enabling relay
	ThisThread::sleep_for(1000);

	// request min level
	dali.send(BROADCAST_C, 0xA2);

	dali_min = dali.recieve();

	// wait after receive
	ThisThread::sleep_for(100);

	// request max level
	dali.send(BROADCAST_C, 0xA1);

	dali_max = dali.recieve();

}


/**
 * Main loop function.
 */
void loop(){

	// light up
	for(float i = 0; i<1.0; i+=0.05){
		set_val_analog(i);
		set_val_dali(i);
		to_computer("intensity = %f\n", i);
		light_info();
		ThisThread::sleep_for(500);
	}

	to_computer("ip = %s\n", Byzance::get_ip_address());

	to_computer("dali_min = %d, dali_max = %d\n", dali_min, dali_max);

	meteo_info();

	// light down
	for(float i = 1; i>0.0; i-=0.05){
		set_val_analog(i);
		set_val_dali(i);
		ThisThread::sleep_for(500);
		light_info();
		to_computer("intensity = %f\n", i);
	}

	to_computer("ip = %s\n", Byzance::get_ip_address());

	meteo_info();

	to_computer("dali_min = %d, dali_max = %d\n", dali_min, dali_max);
}

void set_val_analog(float val){

	to_computer("Dimming level analog = %2.0f%% (%4.2f)\n", val * 100, val);

	if((val >= 0.00) || (val <= 1.0)){
		pwm_dac.write(val);
		to_computer("Successfull.\n");
	} else {
		to_computer("Invalid input.\n");
	}
}

void set_val_dali(float val){

	// rescale dimming
	int my_val =  (int)(dali_min + val * (float)(dali_max - dali_min));	// Dimming 0-100% in range

	to_computer("Dimming level DALI = %d (%4.2f)\n", my_val, val);

	if((my_val >= 0) || (my_val <= 255)){
		dali.send(BROADCAST_DP, my_val);
		to_computer("Successfull.\n");
	} else {
		to_computer("Invalid input.\n");
	}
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

void meteo_info(){

	// Temperature, pressure
	t = ms.calcTemp();
	p = ms.calcPressure();
	to_computer("Temp1=%3.1f. Pressure=%3.1f\n", t, p);

	// Temperature, humidity
	t = sht.readTemp();
	h = sht.readHumidity();

	to_computer("Temp2=%3.1f. Humidity=%3.1f\n", t, h);

}

void light_info(){

	float 	photo_diod;

	// Photodiode
	photo_diod = light_sens.read()*100.0f;
	to_computer("Photodiode: %3.1f%%\n", photo_diod);
}



