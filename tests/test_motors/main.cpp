#include "byzance.h"

#include "PinoutCLV.h"
#include "RollerManager.h"
#include "LightCLV.h"
#include "MFRC522.h"
#include "iButton.h"
#include "PCT2075.h"

#define BYZANCE_OVER_USB 		0

#define USE_ROLLER				1
#define USE_BACKLIGHT			1
#define USE_REED				0
#define USE_IBUTTON				(0 && (CLV_HW_REVISION == CLV_181018))
#define	USE_POE_OUTPUT			(0 && (CLV_HW_REVISION == CLV_181121))
#define	USE_TEMP_MONITOR		(1 && (CLV_HW_REVISION == CLV_181121))


#define	FB_MOTORS_NOT_CONTROLLED_BY_POSTERMANAGER		(101)
#define	FB_POSTERS_OUT_OF_RANGE							(201)
#define	FB_CHANGER_PERIOD_RANGE_TOO_HIGH				(301)
#define	FB_CHANGER_PERIOD_RANGE_TOO_LOW					(302)
#define	FB_RFID_NOT_CONNECTED							(401)
#define	FB_RFID_ERROR									(402)


#if USE_TEMP_MONITOR
	#define I2C_FREQUENCY			100000
	#define TEMP_ADDRESS_IODA 		((char) 0b10010000)	// Sensor near IODA
	#define TEMP_ADDRESS_MID 		((char) 0b10010110)	// Sensor in the middle of the board
	#define TEMP_ADDRESS_RECUP 		((char) 0b10010010)	// Sensor near recuperation resistors
#endif

#if USE_IBUTTON
	// Create object of optocoupled iButton reader -> IN | OUT | GREEN_LED (Not connected) | RED_LED (Not connected)
	iButton readeropto(CLV_IBUTTON_PIN_IN, CLV_IBUTTON_PIN_OUT, CLV_IBUTTON_PIN_GREEN, CLV_IBUTTON_PIN_RED);
#endif

#if USE_REED
	InterruptIn 	reed(CLV_REED_PIN);
	bool			reed_last;
	bool			reed_changed;
	bool			reed_open;
#endif

#if USE_ROLLER
	RollerManager 	roller;
#endif

#if USE_BACKLIGHT
	LightCLV		light(CLV_BACKLIGHT_PIN_RELAY, CLV_BACKLIGHT_PIN_SENSE);
	Thread 			light_thread;
#endif

#if USE_POE_OUTPUT
	DigitalOut		poe_output_pin(Y17, 0);
#endif

#if USE_TEMP_MONITOR
	I2C				i2c_obj(X07, X06);
	PCT2075 		temp_ioda(i2c_obj, TEMP_ADDRESS_IODA );
	PCT2075 		temp_mid(i2c_obj, TEMP_ADDRESS_MID);
	PCT2075 		temp_recup(i2c_obj, TEMP_ADDRESS_RECUP);
#endif


	PwmOut 			*piezo;


#if BYZANCE_OVER_USB
	USBSerial		usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial			pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

/*
 * Prototyp, který bude vybírat, kam se konzole vypisuje
 */
void to_computer(const char* format, ...);


ANALOG_OUTPUT(roller_feedback);

#if USE_ROLLER
/**
 * Blocko output for roller changer range.
 */
MESSAGE_INPUT(roller_range, INTEGER, INTEGER, {

	to_computer("MQTT: Roller range: <%d, %d>\n", arg1, arg2);
	uint8_t ret = roller.set_changer_range(arg1, arg2);

	if(ret != 0){
		roller_feedback(FB_POSTERS_OUT_OF_RANGE);
		to_computer("Roller range: failed %d\n", ret);
	}
});

/*
 * Blocko output - poster changing period (miliseconds)
 */
ANALOG_INPUT(roller_period, {
	uint8_t ret = roller.set_changer_period((int)value);

	if(ret == 1){
		roller_feedback(FB_CHANGER_PERIOD_RANGE_TOO_LOW);
	} else if(ret == 2){
		roller_feedback(FB_CHANGER_PERIOD_RANGE_TOO_HIGH);
	}
	to_computer("Roller period: %dms, ret=%d\n", (int)value, ret);
});


/**
 * Blocko output for individual motor driving.
 */
DIGITAL_INPUT(roller_start_calibration, {
	to_computer("Call start calibration.\n");

	uint8_t ret = roller.start_calibration();
	if(ret != 0){
		roller_feedback(FB_MOTORS_NOT_CONTROLLED_BY_POSTERMANAGER);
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

/*
 * Blocko input - roller error state
 */
ANALOG_OUTPUT(roller_error_state);

/*
 * Blocko input - roller barcode reader state
 */
ANALOG_OUTPUT(roller_barcode_reader_state);
#endif


#if USE_BACKLIGHT
/**
 * Blocko output for individual motor driving.
 */
DIGITAL_INPUT(backlight_active, {
	to_computer("Call backlight_active (%d).\n", value);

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
ANALOG_OUTPUT(backlight_current);
#endif




#if USE_IBUTTON
void show_code_opto(char* code){
	to_computer("Opto iButton code is = %s\n", code);
}
#endif


#if USE_REED
	DIGITAL_OUTPUT(blocko_reed_open);
#endif

#if USE_ROLLER
void roller_error_occured(int err){
	to_computer("roller error %d\n",err);
}
#endif

#if USE_POE_OUTPUT
/**
 * Blocko output for switching on (off) passive 24VDC PoE output from IODA.
 */
DIGITAL_INPUT(poe_output, {
	to_computer("Call poe_output (%d).\n", value);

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


// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
void pre_init(){

	#if BYZANCE_OVER_USB
		ByzanceLogger::init(&usb);
	#else
		ByzanceLogger::init(&pc);
		pc.baud(115200);
	#endif
#if USE_ROLLER
	roller.attach_error_cb(roller_error_occured);
#endif
	ByzanceLogger::set_level(DEBUG_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);
}


void periodic_worker(void){
	while(1){
#if USE_BACKLIGHT
		light.state_machine();
#endif

#if USE_REED
		/*if(reed_last != reed.read()){
			reed_last = !reed_last;
			reed_open = reed_last;
			reed_changed = true;
		}*/
		if(reed.read()){
			reed_open = true;
		}
#endif
		ThisThread::sleep_for(50);
	}
}



void init(){
	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));


#if USE_TEMP_MONITOR
	i2c_obj.frequency(I2C_FREQUENCY);
#endif

#if USE_IBUTTON
	if(readeropto.check_reader()){
		to_computer("readeropto not found\n");
	}

	// Attach function "show_code_opto" to button found callback
	readeropto.attach_button_found(&show_code_opto);
#endif

#if USE_BACKLIGHT
	light_thread.start(&periodic_worker);
	light.lighting_active(true);
#endif
}




void loop(){
	uint32_t uptime, connected;
	Byzance::get_connected_time(&connected);
	Byzance::get_uptime(&uptime);
	to_computer("ip=%s, connected time=%d, uptime=%d\n", Byzance::get_ip_address(), connected, uptime);


#if USE_TEMP_MONITOR
	float t1 = (float)temp_ioda;
	float t2 = (float)temp_mid;
	float t3 = (float)temp_recup;

	to_computer("TEMPREATURE: %5.1f, %5.1f, %5.1f\n", t1, t2, t3);
	blocko_temp_monitor(t1, t2, t3);
#endif

#if USE_BACKLIGHT
	// Send backligth status to blocko
	backlight_status(light.status());
	backlight_current(light.get_average_current());
#endif

#if USE_ROLLER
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

	roller_error_state(roller.get_internal_error());
	roller_barcode_reader_state(roller.get_barcode_state());

#endif


#if USE_REED
	blocko_reed_open(reed_open);
	reed_open = false;
#endif

	ThisThread::sleep_for(4000);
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



