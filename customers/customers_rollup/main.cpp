#include "byzance.h"
#include "PCA9536.h"
#include "Servo.h"
#include "MFRC522.h"
#include "ms5637.h"
#include "SHT21_ncleee.h"

#include "RollerDrive.h"

#define I2C_FREQUENCY			100000

#define MICROPHONE_WINDOW		256		// length (in samples) of integration window
#define MICROPHONE_THRESHOLD	25800 	// threshold for analog value from ADC
#define MICROPHONE_TIMEOUT		1000		// timeout in milliseconds to ignore other peaks in signal

// 0-1
// vyšší hodnota -> silnější filtrování, pomalejší odezva na změny
#define LOW_PASS_COEF 0.8

// hodnota senzoru při úplné tmě
#define LIGHT_OFFSET			0.48

// zesílení - větší číslo znamená větší rozsvícení vitríny při stejném osvětlení
// cca 1.92 pro maximální využití rozsahu
#define LIGHT_COEF				4

void to_computer(const char* format, ...);

uint32_t mic_window[MICROPHONE_WINDOW];

// enable or disable some component
#define USE_RFID			1
#define USE_ROLLER			1
#define USE_METEO			1
#define USE_LIGHT_SENSOR	1
#define USE_MICROPHONE		1
#define USE_BACKLIGHT		1

// if shields are connected to devkit
// set this macro to 1
// devkit uses connector X
// CLV uses connector Y
#define PINSET_DEVKIT 0



#if USE_RFID || USE_METEO

#endif

// MFRC522
#if USE_RFID
	#if PINSET_DEVKIT
		MFRC522		RfChip(X07, X06, I2C_FREQUENCY);
	#else
		MFRC522		RfChip(Y20, Y21, I2C_FREQUENCY);
	#endif

#endif

#if USE_METEO
	#if PINSET_DEVKIT
		I2C		i2c(X07, X06);
	#else
		I2C		i2c(Y20, Y21);
	#endif
	SHT21 		sht(&i2c);
	ms5637 		ms(&i2c);
#endif

#if USE_LIGHT_SENSOR
	#if PINSET_DEVKIT
		AnalogIn	light(X05);
	#else
		AnalogIn	light(Y19);
	#endif
#endif

#if USE_BACKLIGHT
PwmOut backlight(X14);
#endif

PwmOut piezo(Y26);

// magnetic sensor pin
DigitalIn clv_open(X03);

AnalogIn mic(X05);

#if USE_ROLLER
RollerDrive * roller = NULL;
#endif

Timer t;

uint16_t mic_val	= 0;
uint32_t mic_ignore	= 0;

bool mic_prev = 0;

Timer mic_timer;

// magnetic sensor support variables
bool open_current = 0;
bool open_previous = 0;

bool auto_backlight=false;
bool poster_cnt_req=false;

uint8_t rc = 0;
uint8_t tmp8 = 0;

char rfid_buffer[32];
char tmp_buff[8];

#define BYZANCE_OVER_USB 0

ANALOG_OUTPUT(blocko_temperatre_ms5637);
ANALOG_OUTPUT(blocko_pressure_ms5637);
ANALOG_OUTPUT(blocko_temperatre_sht21);
ANALOG_OUTPUT(blocko_humidity_sht21);
ANALOG_OUTPUT(blocko_light_intensity);

#if USE_BACKLIGHT
ANALOG_INPUT(blocko_backlight, {

	to_computer("backlight level = %f\n", value);

	if(auto_backlight){	//if auto backlight is on
		return;
	}
	if(value < 0 || value > 1){
		backlight.write(1);
		return;
	}
	backlight.write(1-value);
});
#endif

#if USE_ROLLER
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
		to_computer("Roller mode: %d - AUTO, ret=%d\n", arg1, roller->set_mode(MODE_AUTO));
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
	to_computer("Roller period: %dms, ret=%d\n", arg1, roller->set_auto_mode_period(arg1));
});

/*
 * Blocko output - auto mode, poster changing period (miliseconds)
 */
MESSAGE_INPUT(blocko_roller_set_poster, INTEGER, {
	to_computer("Roller set poster: %d, ret=%d\n", arg1, roller->set_poster(arg1));
});

/*
 * Blocko input - get poster count
 */
MESSAGE_OUTPUT(blocko_roller_poster_cnt,INTEGER);


/**
 * Blocko output for individual motor driving.
 */
DIGITAL_INPUT(blocko_roller_motors_top_up, {
	if(roller == NULL){
		to_computer("ERROR: roller == NUL\n");
		return;
	}
	to_computer("Roller top up: %d\n",value);
	roller->set_mode(MODE_MAN);
	uint8_t ret = roller->run_ind_motors_up(true, false);

	if(ret != 0){
		to_computer("Roller top up: failed %d\n", ret);
	}
});
DIGITAL_INPUT(blocko_roller_motors_top_down, {
	if(roller == NULL){
		to_computer("ERROR: roller == NUL\n");
		return;
	}
	to_computer("Roller top down: %d\n",value);
	roller->set_mode(MODE_MAN);
	uint8_t ret = roller->run_ind_motors_down(true, false);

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
	roller->set_mode(MODE_MAN);
	uint8_t ret = roller->run_ind_motors_up(false, true);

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
	roller->set_mode(MODE_MAN);
	uint8_t ret = roller->run_ind_motors_down(false, true);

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
	roller->set_mode(MODE_MAN);
	uint8_t ret = roller->run_ind_motors_stop();

	if(ret != 0){
		to_computer("Roller stop: failed %d\n", ret);
	}
});
#endif

/*
 * Blocko input auto backlight (true/false)
 */
DIGITAL_INPUT(blocko_auto_backlight, {
	to_computer("auto_backlight = %d\n", value);
    auto_backlight = value;
});

/*
 * Blocko input to require poster count
 */
DIGITAL_INPUT(blocko_poster_cnt_req, {
		to_computer("blocko_poster_cnt_req = %d\n", value);
		poster_cnt_req = true;
});

#if USE_BACKLIGHT
/*
 * Analog output for backlight
 */
ANALOG_OUTPUT(blocko_backlight_fb);
#endif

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


float light_filtered = 0;
float temperature = 0;
float pressure = 0;
float humidity = 0;
float light_int = 0;

void init(){

	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

	t.start();

	// timer is started automatically after threshold value
	mic_timer.stop();

#if USE_METEO
	i2c.frequency(I2C_FREQUENCY);	// Set I2C frequency
#endif
#if USE_BACKLIGHT
	backlight.write(1.0);
#endif

#if USE_METEO
	// reset barometer
	ms.cmd_reset();
#endif

	// init pullup for magnetic sensor
	clv_open.mode(PullUp);

	/*
	 * init RFID
	 */
#if USE_RFID
	rc = RfChip.PCD_Init();
	if(!rc){
		to_computer("RFchip init done\n");
		// Get the MFRC522 software version
		uint8_t v = RfChip.PCD_ReadRegister(RfChip.VersionReg);
		to_computer("MFRC522 Software Version: 0x%02X", v);
		if (v == 0x91){
			to_computer(" = v1.0");
		} else if (v == 0x92){
			to_computer(" = v2.0");
		} else {
			to_computer(" (unknown)");
		}
		to_computer("\n");
		// When 0x00 or 0xFF is returned, communication probably failed
		if ((v == 0x00) || (v == 0xFF)) {
			to_computer("WARNING: Communication failure, is the MFRC522 properly connected?");
		}
	} else {
		to_computer("***************************\n");
		to_computer("   CARD READER ERROR\n");
		to_computer("***************************\n");
	}

	ThisThread::sleep_for(1000);
#endif

#if USE_ROLLER
	// Roller driver init and config.
	roller = new RollerDrive();
	roller->set_auto_mode_period(20000);
	//roller->set_auto_mode_range(1, 3);
#endif

	// triple beep after init
	for(i=0; i<3; i++) {
		#if USE_BACKLIGHT
		backlight.write(0);
		#endif
		piezo.period_us(366); // 366us = 2.73kHz = resonant frequency
		piezo.write(0.5);
		ThisThread::sleep_for(100);
		piezo.write(0);
		#if USE_BACKLIGHT
		backlight.write(1);
		#endif
		ThisThread::sleep_for(100);
	}
	to_computer("Init done!\n");

	ThisThread::sleep_for(1000);

#if USE_BACKLIGHT
	// LED backlight init setup
	backlight.period_us(500);
	backlight.write(0);
#endif

}




void loop(){
	// Execute every second
	if(t.read_ms()>1000){

		// If roller calibrated and window closed, run motors
		if (clv_open.read() == 0){

			to_computer("roller is open!\n");

#if USE_ROLLER
			if(roller->is_calibrated()){

				// Check poster count change and eventually public new value
				if(poster_cnt != roller->get_poster_count()){
					poster_cnt = roller->get_poster_count();
					blocko_roller_poster_cnt(poster_cnt);
				}
			} else {

				roller->calibration();
				roller->set_mode(MODE_AUTO);
			}
#endif

		}

#if USE_ROLLER
		if(poster_cnt_req){
			blocko_roller_poster_cnt(poster_cnt);
			poster_cnt_req=false;
		}
#endif

#if USE_RFID
		// Look for new cards
		if (RfChip.PICC_IsNewCardPresent()){
			to_computer("card is present\n");

			// Select one of the cards
			if (RfChip.PICC_ReadCardSerial()){
				rfid_buffer[0] = '\0';

				// Print Card UID
				to_computer("Card UID: ");
				for (uint8_t i = 0; i < RfChip.uid.size; i++){
					  sprintf(tmp_buff, "%02X", RfChip.uid.uidByte[i]);
					  strcat(rfid_buffer, tmp_buff);
				}

				blocko_rfid((char*)rfid_buffer);
				to_computer("card uid = %s\n", rfid_buffer);
			}

			// Print Card type
			uint8_t piccType = RfChip.PICC_GetType(RfChip.uid.sak);
			to_computer("PICC Type: %s \n", RfChip.PICC_GetTypeName(piccType));
		} else {
			to_computer("card isn't present\n");
		}
#endif


		/*
		 * handle meteo sensors
		 */
#if USE_METEO
		//temperature and pressure - MS5637
		temperature = ms.calcTemp();
		pressure = ms.calcPressure();
		blocko_temperatre_ms5637(temperature);
		blocko_pressure_ms5637(pressure);
		to_computer("MS5637: p=%5.2f, t=%5.2f; ", pressure, temperature);

		//temperature and humidity - SHT21
		temperature = sht.readTemp();
	    humidity = sht.readHumidity();
	    blocko_humidity_sht21(humidity);
	    blocko_temperatre_sht21(temperature);
		to_computer("h=%5.2f, t=%5.2f\n", humidity, temperature);
#endif

#if USE_LIGHT_SENSOR
		/*
		 * read raw light intensity
		 *
		 * 100% light	-> light.read = 0
		 * 0% light 	-> light.read = cca 0.5
		 */
	    light_int = light.read();
	    to_computer("light_raw: %f\n", light_int);

	    /*
	     * normalize light
	     *
	     * 100% light	-> light_int = 1
	     * 0% light		-> light_int = 0	     *
	     */
	    light_int = 1 - light_int;
	    light_int -= LIGHT_OFFSET;
	    light_int *= LIGHT_COEF;
	    to_computer("light_normalised: %f\n", light_int);

	    // send light data to blocko
	    blocko_light_intensity(light_int);



		/*
		 * handle backlight
		 */
		if(auto_backlight){

			// low pass filter
			light_filtered = light_filtered*LOW_PASS_COEF + abs(light_int)*(1.0-LOW_PASS_COEF);
			to_computer("light_filtered: %f\n", light_filtered);

			#if USE_BACKLIGHT
			blocko_backlight_fb(light_filtered);
			backlight.write(light_filtered);
			#endif

		}
#endif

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


#if USE_MICROPHONE
	 // Handle microphone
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
#endif
	ThisThread::sleep_for(1);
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



