#include "byzance.h"
#include "PCA9536.h"
#include "Servo.h"
#include "MFRC522.h"
#include "ms5637.h"
#include "SHT21_ncleee.h"

// used for relay shield
PCA9536 expander(X07,X06);

// used for servo
// select some pin with timer (needed for PWM)
Servo myservo(X10);

// MFRC522
MFRC522 rfid(X07,X06,X15);

//initiate I2C for SHT21
I2C i2c(X07,X06);
SHT21 sht(&i2c);
AnalogIn   light(X05);
//initiate I2C for MS5637
ms5637 ms(X07,X06);

DigitalIn clv_open(X01);

bool clv_unlock = 0;

bool open_current = 0;
bool open_previous = 0;

Timer t;

uint8_t rc = 0;
uint8_t tmp8 = 0;

int err;
#define BYZANCE_OVER_USB 0

#define     MF1_AUTHENT1A         0x60      // authentication key A
#define     MF1_AUTHENT1B         0x61      // authentication key B

uint8_t keyA[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
uint8_t keyB[6] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

/*
 * BLOCKO OUTPUTS
 */

ANALOG_OUTPUT(temperatre_ms5637);
ANALOG_OUTPUT(pressure_ms5637);
ANALOG_OUTPUT(temperatre_sht21);
ANALOG_OUTPUT(humidity_sht21);
ANALOG_OUTPUT(light_intensity);

DIGITAL_INPUT(blocko_clv_unlock, {
    clv_unlock = value;
})

MESSAGE_OUTPUT(blocko_rfid, STRING);

DIGITAL_OUTPUT(blocko_clv_open);

#if BYZANCE_OVER_USB
USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

void to_computer(const char* format, ...);

// Look for new cards
uint8_t rfid_data[MAX_LEN];

uint8_t buffer[16];

uint32_t i = 0;
uint32_t j = 0;

void pre_init(){

#if BYZANCE_OVER_USB
	ByzanceLogger::init(&usb);
#else
	ByzanceLogger::init(&pc);
	pc.baud(115200);
#endif
	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);
}

void init(){

	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

	t.start();

	rfid.begin();

	// servo is closed
	myservo = 0.0;

	/*
	uint8_t version = rfid.getFirmwareVersion();
	if (! version) {
		to_computer("Didn't find MFRC522 board.");
		while(1); //halt
	}

	to_computer("Found chip MFRC522\n");
	to_computer("Firmware ver. 0x%X\n", version);

	if (rfid.digitalSelfTestPass()) {
		to_computer("Digital self test by MFRC522 passed.\n");
	} else {
		to_computer("Digital self test by MFRC522 failed.\n");
	}
*/

	rfid.writeToRegister(RFCfgReg, 0x70);

	rc = rfid.readFromRegister(RFCfgReg);
	to_computer("RFCfgReg = %X\n", rc);

	rfid.writeToRegister(GsNReg, 0xFF);

	rc = rfid.readFromRegister(GsNReg);
	to_computer("GsNReg = %X\n", rc);

	to_computer("setting output returned %d\n",expander.set_all_outputs());;

	/*
	 * Switch off all relays
	 */
	for(uint8_t i = 0; i<4; i++){
		to_computer("setting val returned %d\n",expander.set_value(i,0));
		Thread::wait(5);
	}

	to_computer("Rellay R1: %d\n",expander.set_value(0,1));
	to_computer("Rellay R1: %d\n",expander.set_value(1,1));
	to_computer("Rellay R3: %d\n",expander.set_value(2,1));

	ms.cmd_reset();	// reset MS5637

	clv_open.mode(PullUp);
}

void loop(){
	/*
	 * Execute every second
	 */
	if(t.read_ms()>1000){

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

		    for (i = 0; i < 64; i++) {

		    	/*
		    	 * Key A
		    	 */
		    	status = rfid.authenticate(MF1_AUTHENT1A, i, keyA, buffer);
		        if (status == MI_OK) {
		        	to_computer("Authenticated block nb. 0x%X with key A.\n", i);

					// Reading block i from the tag into data.
					status = rfid.readFromTag(i, rfid_data);

					if (status == MI_OK) {

					 // If there was no error when reading; print all the hex
					// values in the data.
					for (j = 0; j < 16; j++) {
						to_computer("0x%X, ", rfid_data[j]);

					}

					to_computer("\n");

					} else {
					  to_computer("Read failed.\n");
					}

				/*
				 * Key B
				 */
		        } else {

		        	// If we could not authenticate with the A key, we will try
		            // the B key.
		            status = rfid.authenticate(MF1_AUTHENT1B, i, keyB, buffer);
		            if (status == MI_OK) {

		            	to_computer("Authenticated block nb. 0x%X with key B.\n", i);

		            	status = rfid.readFromTag(i, rfid_data);
		            	if (status == MI_OK) {

		            		for (j = 0; j < 16; j++) {
								to_computer("0x%X, ", rfid_data[j]);
							}

						} else {
							to_computer("Read failed.");
						}

		            } else {
		              to_computer("Access denied at block nb. 0x%X, keys failed\n", i);

		            }
		          }
		        }

				// Stop the tag and get ready for reading a new tag.
				rfid.haltTag();

		} else {
			to_computer("tag error\n ");
		}


		/*
		 * handle meteo sensors
		 */

		//temperature and pressure
		float temperature = ms.calcTemp();
		float p = ms.calcPressure();
		temperatre_ms5637(temperature);
		pressure_ms5637(p);

		//temperature and humidity
		temperature = sht.readTemp();
	    float h = sht.readHumidity();
	    humidity_sht21(h);
	    temperatre_sht21(temperature);

	    //light intensity (0 - 32k)
	    float light_int = (float)(32768-light.read_u16());
	    light_intensity(light_int);


	    /*
	     * Handle open sensor
	     */
	    open_current = clv_open.read();

	    if(open_current!=open_previous){

	    	to_computer("open_current = %d, open_previous = %d\n", open_current, open_previous);

	    	blocko_clv_open(open_current);

	    	open_previous = open_current;
	    }

	    /*
	     * Reset timer
	     */
		t.reset();
	}

	if(clv_unlock){

		to_computer("clv_unlock request\n ");

		// opening sequence
		myservo = 0.65;
		Thread::wait(2000);
		myservo = 0.0;

		clv_unlock = 0;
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



