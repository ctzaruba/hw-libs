#include "byzance.h"

#include "RollerManager.h"
#include "LightCLV.h"

DigitalIn but(USR);

//DigitalOut relay(Y24, 0);
//AnalogIn	current_meas(Y25);

RollerManager 	roller;
LightCLV		light(Y24, Y25);
Thread 			light_thread;

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

uint32_t tmp32 = 0;



/*
 * Prototyp, který bude vybírat, kam se konzole vypisuje
 */
void to_computer(const char* format, ...);




/**
 * Blocko output for roller changer range.
 */
MESSAGE_INPUT(roller_range, INTEGER, INTEGER, {

	to_computer("MQTT: Roller range: <%d, %d>\n", arg1, arg2);
	uint8_t ret = roller.set_changer_range(arg1, arg2);

	if(ret != 0){
		to_computer("Roller range: failed %d\n", ret);
	}
});

/*
 * Blocko output - pster changing period (miliseconds)
 */
ANALOG_INPUT(roller_period, {
	to_computer("Roller period: %dms, ret=%d\n", (int)value, roller.set_changer_period((int)value));
});


/**
 * Blocko output for individual motor driving.
 */
DIGITAL_INPUT(roller_start_calibration, {
	to_computer("Call start calibration.\n");

	uint8_t ret = roller.start_calibration();
	if(ret != 0){
		to_computer("Roller start calibration: failed %d\n", ret);
	}
});



/*
 * Blocko input - get poster count
 */
ANALOG_OUTPUT(roller_poster_cnt);

/*
 * Blocko input - get poster count
 */
ANALOG_OUTPUT(roller_poster_now);

/*
 * Blocko input - is roller calibrated?
 */
DIGITAL_OUTPUT(roller_is_calibrated);


/**
 * Blocko output for individual motor driving.
 */
DIGITAL_INPUT(backlight_active, {
	to_computer("Call backlight_active.\n");

	if(value){
		light.lighting_active(true);
	}else{
		light.lighting_active(false);
	}
});

/*
 * Blocko input - get light status
 */
ANALOG_OUTPUT(backlight_status);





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


void light_function(void){
	static uint8_t i = 0;

	while(1){
		light.state_machine();

		// Send status to blocko
		/*if(i == 100){
			i = 0;
			backlight_status(light.status());
		} else {
			i++;
		}*/
		Thread::wait(50);
	}
}

void init(){
	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

	light_thread.start(&light_function);
	light.lighting_active(true);
}




void loop(){
	//to_computer("ip=%s\n", Byzance::get_ip_address());

	// Send backligth status to blocko
	backlight_status(light.status());

	// Is calibration done?
	if(roller.is_calibrated()){
		// Calibration done
		roller_is_calibrated(true);

		// Send poster count to blocko
		roller_poster_cnt(roller.get_poster_count());

		// Send actual poster number
		roller_poster_now(roller.get_poster_now());
	} else {
		roller_is_calibrated(false);
	}


	Thread::wait(3000);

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



