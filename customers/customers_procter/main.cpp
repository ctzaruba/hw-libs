#include "byzance.h"
#include "DS1820.h"


/*
 * NOTE
 *
 * Sensor converting needs about 500ms
 * that's why measuring is disabled if interval from blocko is lower than 500
 *
 */

DS1820  ds1820(X14);

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

/*
 * Prototyp, který bude vybírat, kam se konzole vypisuje
 */
void to_computer(const char* format, ...);

int interval_ms = 500;

//ANALOG_OUTPUT(blocko_temp);

ANALOG_INPUT(blocko_interval_ms, {

	to_computer("rcvd interval = %f\n", value);

	if(value>500){

		interval_ms = value - 500;

	} else {

		interval_ms = 0;
	}

    to_computer("interval_ms = %d\n", interval_ms);
});

MESSAGE_OUTPUT(blocko_temp, FLOAT, STRING);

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

	if(ds1820.begin()) {
		to_computer("initiated\n");
		ds1820.setResolution(12);
	}else{
		to_computer("sensor not present\n");
	}
}

float temp_raw;

int rc = 0;

void loop(){

	to_computer("ip = %s\n", Byzance::get_ip_address());

	if(interval_ms){

		ds1820.startConversion();   	// start temperature conversion
		ThisThread::sleep_for(500);				// conversion takes 200ms, max. 500ms

		rc = ds1820.read(temp_raw);

		if(rc==0){

			to_computer("temp = %3.1f\n", temp_raw);
			blocko_temp(temp_raw, "valid");

		} else if(rc==1){
			to_computer("sensor not present\n");

			// try to init
			if(ds1820.begin()) {
				to_computer("initiated\n");
				ds1820.setResolution(12);
				blocko_temp(temp_raw, "connected");
			} else {
				to_computer("init failed\n");
				blocko_temp(temp_raw, "error");
			}

		} else if (rc==2){

			to_computer("CRC FAIL, disconnecting\n");
			blocko_temp(temp_raw, "disconnected");

		}

		ThisThread::sleep_for(interval_ms);

	} else {

		blocko_temp(temp_raw, "disabled");

		to_computer("measuring disabled\n");
		ThisThread::sleep_for(1000);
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



