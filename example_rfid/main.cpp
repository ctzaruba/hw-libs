#include "byzance.h"
#include "MFRC522.h"

//initiate I2C for RC522
MFRC522 rfid(X07,X06,X15);//MFRC522    RfChip   (X14, X12, X10, X08, X04);
//zdroj https://github.com/ljos/MFRC522

int err;
#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

void to_computer(const char* format, ...);

// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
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


	rfid.begin();

	uint8_t version = rfid.getFirmwareVersion();
	if (! version) {
		to_computer("Didn't find MFRC522 board.");
		while(1); //halt
	}

	to_computer("Found chip MFRC522\n");
	to_computer("Firmware ver. 0x%X", version);

	if (rfid.digitalSelfTestPass()) {
		to_computer("Digital self test by MFRC522 passed.");
	} else {
		to_computer("Digital self test by MFRC522 failed.");
	}


}

void loop(){

	// Look for new cards
	uint8_t data[MAX_LEN];
	int status = rfid.requestTag(MF1_REQIDL, data);
	uint8_t serial[5];
	to_computer("ahovdfvsdj\n");
	if (status == MI_OK) {
		to_computer("tag detected\n ");
		to_computer("type %x ,%x\n",data[0],data[1]);

		// calculate the anti-collision value for the currently detected
		// tag and write the serial into the data array.
		status = rfid.antiCollision(data);
		memcpy(serial, data, 5);
		to_computer("The serial nb of the tag is: ");
		for(uint8_t i = 0; i < 3; i++) {
		  to_computer("%x,",serial[i]);
		}
		to_computer("%x\n",serial[3]);

	}
	Thread::wait(1000);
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
