#include "byzance.h"

#include "RollerManager.h"

DigitalIn but(USR);

DigitalOut relay(X01, 0);

RollerManager roller;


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
 * Blocko output for roller auto range config.
 */
MESSAGE_INPUT(roller_range, INTEGER, INTEGER, {

	to_computer("MQTT: Roller range: <%d, %d>\n", arg1, arg2);
	uint8_t ret = roller.set_changer_range(arg1, arg2);

	if(ret != 0){
		to_computer("Roller range: failed %d\n", ret);
	}
});

/*
 * Blocko output - auto mode, poster changing period (miliseconds)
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
MESSAGE_OUTPUT(blocko_roller_poster_cnt, INTEGER);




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

	/*piezo.write(0.5);
	piezo.period_us(336);
	relay = 0;
	br = new EM1300(Y10,Y09,115200);
	br->attach_new_barcode_cb(evt.event(new_bc_wrap));
	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
	rm.attach_pushed(evt.event(button_pushed));
	rm.attach_released(evt.event(button_released));
	pm.attach_calibration_timeout_cb(evt.event(calibration_failed));
	if(rm.get_state(RMControllerONOFF)){
		pm.lock_mm();
		pm.attach_calibration_done_cb(evt.event(start_poster_change));
		evt.call_in(2000, calibrate_wrap);
		poster_changing = true;
	}else{
		mm1.lock();
	}
	//mm1.lock();
	piezo.write(0);
	MotorsManager::attach_error_cb(evt.event(mot_err_occ));
	//piezo.write(0);
	//mm1.lock();

	*/
}




void loop(){
	//br_timer.start();

	//evt.call_in(45000,poster_changer);
	//to_computer("run vals %f %f\n",pm._time_to_run(2,1),pm._fx(1));
	//evt.dispatch_forever();

	to_computer("ip=%s\n", Byzance::get_ip_address());
	Thread::wait(10000);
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



