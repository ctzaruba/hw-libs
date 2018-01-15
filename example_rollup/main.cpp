#include "byzance.h"
#include "PCA9536.h"
#include "Servo.h"
#include "MFRC522.h"
#include "ms5637.h"
#include "SHT21_ncleee.h"

#include "RollerDrive.h"

#define MICROPHONE_WINDOW		256		// length (in samples) of integration window
#define MICROPHONE_THRESHOLD	26000 	// threshold for analog value from ADC
#define MICROPHONE_TIMEOUT		800		// timeout in milliseconds to ignore other peaks in signal
#define COEF 0.7

void to_computer(const char* format, ...);

uint32_t mic_window[MICROPHONE_WINDOW];

// used for servo
// select some pin with timer (needed for PWM)
Servo myservo(X15);

// MFRC522
MFRC522 rfid(Y20, Y21, NC);

//initiate I2C for SHT21
I2C i2c(Y20, Y21);
SHT21 sht(&i2c);
AnalogIn   light(Y19);
//initiate I2C for MS5637
ms5637 ms(Y20,Y21);

PwmOut backlight(X14);

PwmOut piezo(Y26);

// magnetic sensor pin
DigitalIn clv_open(Y18);

DigitalIn usr(USER_BUTTON);

AnalogIn mic(Y25);


RollerDrive * roller = NULL;

Timer t;

uint16_t mic_val	= 0;
uint32_t mic_ignore	= 0;

bool mic_prev = 0;

Timer mic_timer;

/*
 * Unlocking servo
 */
bool clv_unlock = 0;

// magnetic sensor support variables
bool open_current = 0;
bool open_previous = 0;

bool auto_backlight=true;

uint8_t rc = 0;
uint8_t tmp8 = 0;

int err;
#define BYZANCE_OVER_USB 0

ANALOG_OUTPUT(blocko_temperatre_ms5637);
ANALOG_OUTPUT(blocko_pressure_ms5637);
ANALOG_OUTPUT(blocko_temperatre_sht21);
ANALOG_OUTPUT(blocko_humidity_sht21);
ANALOG_OUTPUT(blocko_light_intensity);

ANALOG_INPUT(blocko_backlight, {
	if(auto_backlight){	//if auto backlight is on
		return;
	}
	if(value < 0 || value > 1){
		backlight.write(1);
		return;
	}
	backlight.write(1-value);
});


/**
 * Blocko output for roller auto range config.
 */
MESSAGE_INPUT(blocko_roller_range, INTEGER, INTEGER, {
	if(roller == NULL){
		to_computer("ERROR: roller == NUL\n");
		return;
	}
	to_computer("Roller range: <%d, %d>\n", arg1, arg2);
	uint8_t ret = roller->set_auto_mode_range(arg1, arg2);

	if(ret != 0){
		to_computer("Roller range: failed %d\n", ret);
	}
});

/*
 * Blocko output for roller mode
 */
MESSAGE_INPUT(blocko_roller_mode, INTEGER, {
	if(arg1 == 1) {
		to_computer("Roller mode: %d - AUTO, ret=%\n", arg1, roller->set_mode(MODE_AUTO));
	} else if(arg1 == 2) {
		to_computer("Roller mode: %d - POSTER, ret=%d\n", arg1, roller->set_mode(MODE_POSTER));
	} else{
		to_computer("Roller mode: %d - MAN, ret=%d\n", arg1, roller->set_mode(MODE_MAN));
	}
});


/*
 * Blocko output - auto mode, poster changing period (miliseconds)
 */
MESSAGE_INPUT(blocko_roller_period, INTEGER, {
	to_computer("Roller period: %dms, ret=%\n", arg1, roller->set_auto_mode_period(arg1));
});

/*
 * Blocko output - auto mode, poster changing period (miliseconds)
 */
MESSAGE_INPUT(blocko_roller_set_poster, INTEGER, {
	to_computer("Roller set poster: %d, ret=%\n", arg1, roller->set_poster(arg1));
});

/*
 * Blocko input - get poster count
 */
MESSAGE_OUTPUT(blocko_roller_poster_cnt,INTEGER);


/**
 * Blocko output for individual motor driving.
 */
DIGITAL_INPUT(blocko_roller_motor_top_up, {
	if(roller == NULL){
		to_computer("ERROR: roller == NUL\n");
		return;
	}
	to_computer("Roller top up: %d\n",value);
	uint8_t ret = roller->run_ind_motor_up(true, false);

	if(ret != 0){
		to_computer("Roller top up: failed %d\n", ret);
	}
});
DIGITAL_INPUT(blocko_roller_motor_top_down, {
	if(roller == NULL){
		to_computer("ERROR: roller == NUL\n");
		return;
	}
	to_computer("Roller top down: %d\n",value);
	uint8_t ret = roller->run_ind_motor_down(true, false);

	if(ret != 0){
		to_computer("Roller top down: failed %d\n", ret);
	}
});

DIGITAL_INPUT(blocko_roller_motor_bottom_up, {
	if(roller == NULL){
		to_computer("ERROR: roller == NUL\n");
		return;
	}
	to_computer("Roller bottom up: %d\n",value);
	uint8_t ret = roller->run_ind_motor_up(false, true);

	if(ret != 0){
		to_computer("Roller bottom up: failed %d\n", ret);
	}
});

DIGITAL_INPUT(blocko_roller_motor_bottom_down, {
	if(roller == NULL){
		to_computer("ERROR: roller == NUL\n");
		return;
	}
	to_computer("Roller bottom down: %d\n",value);
	uint8_t ret = roller->run_ind_motor_down(false, true);

	if(ret != 0){
		to_computer("Roller bottom down: failed %d\n", ret);
	}
});

DIGITAL_INPUT(blocko_roller_motor_stop, {
	if(roller == NULL){
		to_computer("ERROR: roller == NUL\n");
		return;
	}
	to_computer("Roller stop: %d\n",value);
	uint8_t ret = roller->run_ind_motor_stop();

	if(ret != 0){
		to_computer("Roller stop: failed %d\n", ret);
	}
});


/*
 * Blocko input for servo
 */
DIGITAL_INPUT(blocko_clv_unlock, {
    clv_unlock = value;
});

/*
 * Blocko input auto backlight (true/false)
 */
DIGITAL_INPUT(blocko_auto_backlight, {
    auto_backlight = value;
});

/*
 * Analog output for backlight
 */
ANALOG_OUTPUT(blocko_backlight_fb);
/*
 * Digital output for magnetic sensor
 */
DIGITAL_OUTPUT(blocko_clv_open);

/*
 * Digital output for microphone
 */
DIGITAL_OUTPUT(blocko_microphone);

/*
 * RFID reader output
 */
MESSAGE_OUTPUT(blocko_rfid, STRING);




#if BYZANCE_OVER_USB
USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif



// Look for new cards
uint8_t rfid_data[MAX_LEN];
uint8_t buffer[16];
uint32_t i = 0;
uint8_t poster_cnt = 0;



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

	t.start();

	// timer is started automatically after threshold value
	mic_timer.stop();

	// servo is closed
	myservo = 0.65;
	backlight.write(1.0);

	// reset barometer
	ms.cmd_reset();

	// init pullup for magnetic sensor
	clv_open.mode(PullUp);

	/*
	 * init RFID
	 * set power + gain to maximum and read back
	 */
	rfid.begin();
	rfid.writeToRegister(RFCfgReg, 0x70);

	rc = rfid.readFromRegister(RFCfgReg);
	to_computer("RFCfgReg = %X\n", rc);

	rfid.writeToRegister(GsNReg, 0xFF);

	rc = rfid.readFromRegister(GsNReg);
	to_computer("GsNReg = %X\n", rc);


	// Roller driver init and config.
	roller = new RollerDrive();
	roller->set_auto_mode_period(20000);
	//roller->set_auto_mode_range(1, 3);

	// triple beep after init
	for(i=0; i<3; i++) {
		backlight.write(0);
		piezo.period_us(366); // 366us = 2.73kHz = resonant frequency
		piezo.write(0.5);
		Thread::wait(100);
		piezo.write(0);
		backlight.write(1);
		Thread::wait(100);
	}

	// LED backlight init setup
	backlight.period_us(33);
	backlight.write(1.0);
}

void loop(){
	/*
	 * Execute every second
	 */
	if(t.read_ms()>1000){

		// If roller calibrated and window closed, run motors
		if (clv_open.read() == 0){
			if(roller->is_calibrated()){
				roller->set_mode(MODE_AUTO);

				// Check poster count change and eventually public new value
				if(poster_cnt != roller->get_poster_count()){
					poster_cnt = roller->get_poster_count();
					blocko_roller_poster_cnt(poster_cnt);
				}
			} else {
				roller->calibration();
			}
		}

		// clean buffer
		memset(rfid_data, 0x00, 16);

		/*
		 * If we find a tag, this will be the type of that tag.
	 	 * 0x4400 = Mifare_UltraLight
	 	 * 0x0400 = Mifare_One(S50)
	 	 * 0x0200 = Mifare_One(S70)
	 	 * 0x0800 = Mifare_Pro(X)
	 	 * 0x4403 = Mifare_DESFire
	 	 */
		int status = rfid.requestTag(MF1_REQIDL, rfid_data);
		if (status == MI_OK) {

			to_computer("tag detected, type: ");

			if((rfid_data[0]==0x44)&&(rfid_data[1]==0x00)){
				to_computer("MifareUltraLight\n");
			} else if((rfid_data[0]==0x04)&&(rfid_data[1]==0x00)){
				to_computer("MifareOne-S50\n");
			} else if ((rfid_data[0]==0x02)&&(rfid_data[1]==0x00)){
				to_computer("MifareOne(S70)\n");
			} else if ((rfid_data[0]==0x08)&&(rfid_data[1]==0x00)){
				to_computer("MifarePro(X)\n");
			} else if ((rfid_data[0]==0x44)&&(rfid_data[1]==0x03)){
				to_computer("MifareDESFire\n");
			} else {
				to_computer("unknown\n");
			}

			// calculate the anti-collision value for the currently detected
			// tag and write the serial into the data array.
			status = rfid.antiCollision(rfid_data);
			if (status == MI_OK) {
				to_computer("collision status OK\n");
			} else {
				to_computer("collision status ERROR\n");
			}

			char blocko_buffer[32];
			char blocko_tmp[16];

			to_computer("After AntiCollision = ");
			blocko_buffer[0] = '\0';
			for(uint8_t i = 0; i < 16; i++) {
			  to_computer("%02X, ", rfid_data[i]);
			  sprintf(blocko_tmp, "%02X", rfid_data[i]);
			  strcat(blocko_buffer, blocko_tmp);
			}
			to_computer("\n");

			// send card number to Homer
			blocko_rfid((char*)blocko_buffer);

		    memcpy(buffer, rfid_data, 16);

		    rfid.selectTag(buffer);

			// Stop the tag and get ready for reading a new tag.
			rfid.haltTag();

		} else {
			//to_computer("tag error\n ");
		}


		/*
		 * handle meteo sensors
		 */

		//temperature and pressure
		float temperature = ms.calcTemp();
		float p = ms.calcPressure();
		blocko_temperatre_ms5637(temperature);
		blocko_pressure_ms5637(p);
		to_computer("ms5637: p=%f t=%f\n",p,temperature);
		//temperature and humidity
		temperature = sht.readTemp();
	    float h = sht.readHumidity();
	    blocko_humidity_sht21(h);
	    blocko_temperatre_sht21(temperature);
		to_computer("ms5637: h=%f t=%f\n",h,temperature);
	    //light intensity (0 - 32k)
	    float light_int = (float)(32768-light.read_u16());
	    blocko_light_intensity(light_int);
		to_computer("light: %f\n",light_int);

		/*
		 * handle baclight
		 */

		if(auto_backlight){

			static float light_filtered = 0;
			light_filtered = light_filtered*COEF + abs(light_int)*(1.0-COEF);
			printf("filtered is %f setting %f\n",light_filtered,(light_filtered/32768.0));
			float val = light_filtered/32768.0 ;
			blocko_backlight_fb(val);
			backlight.write(val);//1.0-(light_filtered/32768.0));
		}


	    /*
	     * Handle magnetic open sensor
	     */
	    open_current = clv_open.read();

	    if(open_current!=open_previous){

	    	to_computer("open_current = %d, open_previous = %d\n", open_current, open_previous);


	    	blocko_clv_open(!open_current);
	    	open_previous = open_current;
	    }

	    /*
	     * Reset timer
	     */
		t.reset();
	}

	if(clv_unlock || usr.read()){

		to_computer("clv_open request\n ");

		// opening sequence
		piezo.period_us(366); // 366us = 2.73kHz = resonant frequency
		piezo.write(0.5);
		myservo = 0.0;
		Thread::wait(1000);
		myservo = 0.65;
		piezo.write(0);

		clv_unlock = 0;
	}

	/*
	 * Handle microphone
	 */

	// integrate values

	// shift integration window values to the right
	for(int i = MICROPHONE_WINDOW - 2; i >= 0; i--){
		mic_window[i + 1] = mic_window[i];
	}

	// new sample to the left
	mic_window[0] = mic.read_u16();

	// calculate integral result over window
	uint32_t mic_value = 0;
	for(uint32_t i = 0; i<MICROPHONE_WINDOW; i++){
		mic_value += mic_window[i];
	}
	mic_value /= MICROPHONE_WINDOW;

	/*
	 * integral result exceeded threshold
	 */
	if(mic_value>MICROPHONE_THRESHOLD){

		// rise edge (current value is high and previous is low)
		if(!mic_prev){

			/*
			 * first peak in sequence of peaks
			 * send info to homer and start ignoring other peaks for defined time
			 * other peaks could be material flicker noise or interference
			 */
			if(mic_ignore == 0){
				mic_timer.reset();
				mic_timer.start();

				blocko_microphone(1);
				to_computer("blocko_microphone signal sent, ignoring started\n");

				mic_ignore = 1;
			}

		}

		mic_prev = 1;

	} else {

		// fall edge (current value is low and previous was high)
		if(mic_prev){

		}

		mic_prev = 0;
	}

	/*
	 * ignoring is enabled for long time
	 * disable it
	 */
	if((mic_timer.read_ms()>MICROPHONE_TIMEOUT) && mic_ignore){
		to_computer("ignoring stopped\n");
		mic_ignore = false;
		mic_timer.reset();
		mic_timer.stop();

		blocko_microphone(0);
	}

	Thread::wait(1);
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



