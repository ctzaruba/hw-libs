#include "byzance.h"

#include "PinoutCLV.h"
#include "RollerManager.h"
#include "LightCLV.h"
#include "MFRC522.h"
#include "iButton.h"
#include "PCT2075.h"

#define BYZANCE_OVER_USB 			0

// List of modules in CLV unit. Every module can be turned on/off independently.
#define USE_ROLLER					1
#define USE_BACKLIGHT				0
#define USE_REED					0
#define USE_IBUTTON					(0 && (CLV_HW_REVISION == CLV_181018))
#define	USE_TEMP_MONITOR			(1 && (CLV_HW_REVISION == CLV_181121))
#define	USE_POE_OUTPUT				(0 && (CLV_HW_REVISION == CLV_181121))


#define	FB_MOTORS_NOT_CONTROLLED_BY_POSTERMANAGER		(101)
#define	FB_POSTERS_OUT_OF_RANGE							(201)
#define	FB_CHANGER_PERIOD_RANGE_TOO_HIGH				(301)
#define	FB_CHANGER_PERIOD_RANGE_TOO_LOW					(302)
#define	FB_IBUTTON_NOT_CONNECTED						(401)

// Additive prefix (PRFX) for publishing states/error from hardware to blocko.
// Each CLV module has own prefix to uniquely identify every state/error.
#define	FB_PRFX_ROLLER				((uint32_t) 100)
#define	FB_PRFX_BACKLIGHT			((uint32_t) 200)
#define	FB_PRFX_REED				((uint32_t) 300)
#define	FB_PRFX_IBUTTON				((uint32_t) 400)
#define	FB_PRFX_TEMP_MONITOR		((uint32_t) 500)
#define	FB_PRFX_POE_OUTPUT			((uint32_t) 600)

#define	FB_SUM_ROLLER(ERR_CODE)		((uint32_t)(FB_PRFX_ROLLER + ERR_CODE))





// CLV basic config values
#define SYSTEM_STARTUPTIME			((uint32_t) 15) // Idle time [s] after power. Than CLV starts sending states/errors to blocko.


#if USE_TEMP_MONITOR
	#define TEMP_I2C_FREQUENCY		100000
	#define TEMP_ADDRESS_IODA 		((char) 0b10010000)	// Sensor near IODA
	#define TEMP_ADDRESS_MID 		((char) 0b10010110)	// Sensor in the middle of the board
	#define TEMP_ADDRESS_RECUP 		((char) 0b10010010)	// Sensor near recuperation resistors
#endif



#if BYZANCE_OVER_USB
	USBSerial		usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial			pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

// Function header for debug log output
void to_computer(const char* format, ...);


// Common and shared objects
EventQueue 			evt(32 * EVENTS_EVENT_SIZE);
Thread 				t;
uint32_t 			uptime, connected_time;



#if USE_ROLLER
	RollerManager 	roller;
#endif

#if USE_BACKLIGHT
	LightCLV		backlight(CLV_BACKLIGHT_PIN_RELAY, CLV_BACKLIGHT_PIN_SENSE);
#endif

#if USE_REED
	DigitalIn 		reed(CLV_REED_PIN);
	bool			reed_open;
#endif

#if USE_IBUTTON
	// Create object of optocoupled iButton reader -> IN | OUT | GREEN_LED (Not connected_time) | RED_LED (Not connected_time)
	iButton 		ibutton(CLV_IBUTTON_PIN_IN, CLV_IBUTTON_PIN_OUT, CLV_IBUTTON_PIN_GREEN, CLV_IBUTTON_PIN_RED);
#endif

#if USE_TEMP_MONITOR
	I2C				i2c_obj(X07, X06);
	PCT2075 		temp_ioda(i2c_obj, TEMP_ADDRESS_IODA );
	PCT2075 		temp_mid(i2c_obj, TEMP_ADDRESS_MID);
	PCT2075 		temp_recup(i2c_obj, TEMP_ADDRESS_RECUP);
#endif

#if USE_POE_OUTPUT
	DigitalOut		poe_output_pin(Y17);
#endif






//###################################################################################
//##
//## BLOCKO IN/OUT DEFINITIONS
//##
//###################################################################################
#if USE_ROLLER
	/**
	 * Blocko input - get all return values, states and error of Roller module
	 */
	ANALOG_OUTPUT(roller_feedback);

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
	 * Blocko output for roller changer range.
	 */
	MESSAGE_INPUT(roller_range, INTEGER, INTEGER, {

		to_computer("MQTT: Roller range: <%d, %d>\n", arg1, arg2);
		RollerError ret = roller.set_changer_range(arg1, arg2);

		if(ret != ROLLER_NO_ERROR){
			roller_feedback(FB_SUM_ROLLER(ret));
			to_computer("Roller range: failed %d\n", FB_SUM_ROLLER(ret));
		}
	});

	/*
	 * Blocko output - poster changing period (miliseconds)
	 */
	ANALOG_INPUT(roller_period, {
		RollerError ret = roller.set_changer_period((int)value);
		roller_feedback(FB_SUM_ROLLER(ret));
		to_computer("MQTT: Roller period: %dms, ret=%d\n", (int) value, FB_SUM_ROLLER(ret));
	});


	/**
	 * Blocko output for individual motor driving.
	 */
	DIGITAL_INPUT(roller_start_calibration, {
		to_computer("Call start calibration.\n");

		RollerError ret = roller.start_calibration();
		if(ret != ROLLER_NO_ERROR){
			roller_feedback(FB_SUM_ROLLER(ret));
			to_computer("Roller start calibration: failed %d\n", FB_SUM_ROLLER(ret));
		}
	});
#endif


#if USE_BACKLIGHT
	/**
	 * Blocko output for individual motor driving.
	 */
	DIGITAL_INPUT(backlight_active, {
		to_computer("Call backlight_active (%d).\n", value);

		if(value){
			backlight.lighting_active(true);
		}else{
			backlight.lighting_active(false);
		}
	});

	/*
	 * Blocko input - get light status
	 */
	ANALOG_OUTPUT(backlight_status);
	ANALOG_OUTPUT(backlight_current);
#endif


#if USE_IBUTTON
	MESSAGE_OUTPUT(blocko_ibutton_code, STRING);
#endif


#if USE_REED
	DIGITAL_OUTPUT(blocko_reed_open);
#endif

#if USE_ROLLER
	/**
	 * Asynchronous callback with error event from RollerManager class.
	 */
	void roller_error_occured(RollerError err){
		roller_feedback((uint32_t) FB_SUM_ROLLER(err));
		to_computer("Asynchronous roller status: %d\n", (uint32_t) FB_SUM_ROLLER(err));

		// Read and publish also barcode reader status (only to have all informations in blocko)
		RollerError ret = roller.get_barcode_state();
		to_computer("Asynchronous barcode reader status: %d\n", (uint32_t) FB_SUM_ROLLER(ret));
		roller_feedback((uint32_t) FB_SUM_ROLLER(ret));
	}

	/**
	 * Asynchronous callback returns number of target poster. Motors are running to desired poster when function called.
	 */
	void roller_poster_changing(int num){
		to_computer("Roller running to poster: %d\n", num);
	}

	void roller_poster_reached(int num){
		roller_poster_now(num);
		to_computer("Roller reached poster: %d\n\n", num);
	}


#endif

#if USE_POE_OUTPUT
	/**
	 * Blocko output for switching on (off) passive 24VDC PoE output from IODA.
	 */
	DIGITAL_INPUT(poe_output, {
		to_computer("Call PoE output: %d\n", value);

		if(value){
			poe_output_pin.write(1);
		}else{
			poe_output_pin.write(0);
		}
	});
#endif

#if USE_TEMP_MONITOR
	MESSAGE_OUTPUT(blocko_temp_monitor, FLOAT, FLOAT, FLOAT);
#endif



//###################################################################################
//##
//## PROJECT CORE FUNCTIONS
//##
//###################################################################################
#if USE_ROLLER
	void roller_state_machine(void){
		static uint32_t time_cntr = SYSTEM_STARTUPTIME;	// Preset startuptime
		static bool is_calibrated_previous = false;	// Set default value.
		bool is_calibrated;
		bool send;
		uint32_t uptime, time_period;

		// No activity after system reboot, wait specific time before publishing first value.
		Byzance::get_uptime(&uptime);
		if (uptime < SYSTEM_STARTUPTIME){
			return;
		}
		send = false;
		is_calibrated = roller.is_calibrated() ;

		// Preset time period between each publish.
		if (is_calibrated == true){
			time_period = 300;
		} else {
			time_period = 10;
		}

		// If state changes, publish value immediately and set precalculated period.
		if (is_calibrated != is_calibrated_previous){
			is_calibrated_previous = is_calibrated;
			send = true;
			time_cntr = uptime  + time_period;
		}

		// If state is constant, publish value periodically.
		if ((uptime >= time_cntr)){
			time_cntr = uptime  + time_period;
			send = true;
		}

		// Publish values if needed.
		if (send){
			roller_is_calibrated(is_calibrated);	// Send state to blocko
			to_computer("Roller calibrated: %s\n", is_calibrated ? "true" : "false");

			// Send poster count to blocko if Roller is calibrated
			if(is_calibrated){
				roller_poster_cnt(roller.get_poster_count());
			} else {
				// If Roller is not calibrated ask for roller state and publish it.
				roller_error_occured(roller.get_internal_error());
			}
		}
	}
#endif

#if USE_REED
	inline void reed_state_machine(void){
		if(reed.read()){
			reed_open = true;
		}
	}

	inline void reed_public(void){
		static uint32_t time_cntr = SYSTEM_STARTUPTIME;	// Preset startuptime
		static bool reed_open_previous = false;	// Set default value.
		bool send;
		uint32_t uptime, time_period;

		// No activity after system reboot, wait specific time before publishing first value.
		Byzance::get_uptime(&uptime);
		if (uptime < SYSTEM_STARTUPTIME){
			return;
		}
		send = false;

		// Preset time period between each publish.
		if (reed_open == false){
			time_period = 300;
		} else {
			time_period = 10;
		}

		// If state changes, publish value immediately and set precalculated period.
		if (reed_open != reed_open_previous){
			reed_open_previous = reed_open;
			send = true;
			time_cntr = uptime  + time_period;
		}

		// If state is constant, publish value periodically.
		if ((uptime >= time_cntr)){
			time_cntr = uptime  + time_period;
			send = true;
		}

		// Publish values if needed.
		if (send){
			blocko_reed_open(reed_open);	// Send status to blocko
			to_computer("Reed open: %s\n", reed_open ? "true" : "false");
			reed_open = false;				// Reset status to "safe" value
		}


	}
#endif


#if USE_BACKLIGHT
	/**
	 * Send backlight status to blocko. The more often called this function, the better the event resolution.
	 */
	inline void backlight_public(void){
		static uint32_t time_cntr = SYSTEM_STARTUPTIME;	// Preset startuptime
		static BacklightStatus status_previous = LIGHT_CLV_STATUS_OK;	// Set default value.
		bool send;
		uint32_t uptime, time_period;

		// No activity after system reboot, wait specific time before publishing first value.
		Byzance::get_uptime(&uptime);
		if (uptime < SYSTEM_STARTUPTIME){
			return;
		}

		// Read out all key informations about the component.
		BacklightStatus status = backlight.status();
		uint16_t current = backlight.get_average_current();
		send = false;

		// Preset time period between each publish.
		if (status == LIGHT_CLV_STATUS_OK){
			time_period = 300;
		} else {
			time_period = 30;
		}

		// If state changes, publish value immediately and set precalculated period.
		if (status != status_previous){
			status_previous = status;
			send = true;
			time_cntr = uptime  + time_period;
		}

		// If state is constant, publish value periodically.
		if ((uptime >= time_cntr)){
			time_cntr = uptime  + time_period;
			send = true;
		}

		// Publish values if needed.
		if (send){
			backlight_status(status);
			backlight_current((float)current);
			to_computer("Backlight status: %2d\n", status);
			to_computer("Backlight Current: %5d\n", current);
		}
	}

	/**
	 * State machine for module internal processing. Must be called periodically.
	 */
	inline void backlight_state_machine(void){
		backlight.state_machine();
	}
#endif


#if USE_IBUTTON
	void ibutton_public(char* code){
		blocko_ibutton_code(code);
		to_computer("iButton code is = %s-\n", code);
	}

	void ibutton_state_machine(void){
		if(ibutton.check_reader()){
			roller_feedback(FB_IBUTTON_NOT_CONNECTED);
			to_computer("iButton reader not found.\n");
		}
	}
#endif


#if USE_TEMP_MONITOR
	/**
	 * Read all embedded digital thermometers (blocking function) and public data to blocku.
	 */
	inline void temp_monitor_public(void){
		float t1 = (float)temp_ioda;
		float t2 = (float)temp_mid;
		float t3 = (float)temp_recup;

		to_computer("TEMPREATURE: %5.1f, %5.1f, %5.1f\n", t1, t2, t3);
		blocko_temp_monitor(t1, t2, t3);
	}
#endif





//###################################################################################
//##
//## PROJECT INIT, PREINIT ADN MAIN LOOP FUNCTIONS
//##
//###################################################################################


/**
 * Byzance preinit function.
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

	#if USE_ROLLER
		roller.attach_error_cb(roller_error_occured);
		roller.attach_poster_changing_cb(roller_poster_changing);
		roller.attach_poster_reached_cb(roller_poster_reached);
	#endif
}


// fullid=002700373136510236363332
void init(){
	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

	// Start the event queue
	t.start(callback(&evt, &EventQueue::dispatch_forever));

#if USE_ROLLER
	// Register related functions
	evt.call_every(5000, roller_state_machine);
#endif

#if USE_BACKLIGHT
	// Backlight active - default state
	backlight.lighting_active(true);

	// Register related functions
	evt.call_every(100, backlight_state_machine);	// Backlight processing state machine
	evt.call_every(1000, backlight_public);			// Send backlight status to blocko
#endif

#if USE_REED
	// Register related functions
	evt.call_every(200, reed_state_machine);	// Reed processing state machine
	evt.call_every(5000, reed_public);		// Send reed status to blocko
#endif

#if USE_IBUTTON
	// Attach function to public found iButton tag
	ibutton.attach_button_found(&ibutton_public);
#endif

#if USE_TEMP_MONITOR
	i2c_obj.frequency(TEMP_I2C_FREQUENCY);
	evt.call_every(30000, temp_monitor_public);			// Send unit internal temperatures to blocko
#endif

#if USE_POE_OUTPUT
	// PoE output disabled - default state
	poe_output_pin.write(0);
#endif



}




void loop(){
	Byzance::get_connected_time(&connected_time);
	Byzance::get_uptime(&uptime);
	to_computer("ip=%s, connected_time time=%d, uptime=%d, full ID=%s\n", Byzance::get_ip_address(), connected_time, uptime, Byzance::get_full_id());

	to_computer("int logger errors: %d\n", InterruptLogger::get_alloc_error());
	ThisThread::sleep_for(5000);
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



