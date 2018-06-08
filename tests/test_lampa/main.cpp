#include "byzance.h"
#include "Dali.h"

#define BYZANCE_OVER_USB 	0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); 	// tx, rx
#endif

Dali 			dali(Y02, Y03);
PwmOut 			pwm_dac(Y06);

// Prototyp, který bude vybírat, kam se konzole vypisuje
void set_val_analog(float val);
void set_val_dali(float val);
void to_computer(const char* format, ...);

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

	// Reset lamp DALI driver
	dali.send(BROADCAST_C, RESET);
	Thread::wait(10);
	dali.send(BROADCAST_C, RESET);
	Thread::wait(10);
	dali.init();

	pwm_dac.period_us(200);
}


/**
 * Main loop function.
 */
void loop(){

	to_computer("starting test\n");

	// light up
	for(float i = 0; i<1.0; i+=0.05){
		set_val_analog(i);
		set_val_dali(i);
		to_computer("intensity = %f\n", i);
		Thread::wait(1000);
	}

	// light down
	for(float i = 1; i<0; i-=0.05){
		set_val_analog(i);
		set_val_dali(i);
		Thread::wait(1000);
		to_computer("intensity = %f\n", i);
	}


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

	//int my_val =  (int)(value *255.0);					// Dimming 0-100% in range 0-255.
	int my_val =  (int)(160 + val * (float)(245 - 160));	// Dimming 0-100% in range 160-245 (Meanwell LED driver).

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



