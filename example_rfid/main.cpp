#include "byzance.h"
#include "MFRC523.h"

//initiate I2C for RC522
MFRC523 rfid(X07,X06,X15);//MFRC522    RfChip   (X14, X12, X10, X08, X04);
//zdroj https://github.com/ljos/MFRC522

int err;
#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

int rh, temp;
//int error;
float relHumidity, temperature;
int userRegister;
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
#if BYZANCE_OVER_USB
	usb.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	//usb.printf("Version = %c%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
	usb.printf("Waiting for init...\n");
	usb.printf("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
#else
    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    //pc.printf("Version = %c%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
    pc.printf("Waiting for init...\n");
	pc.printf("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
#endif

	rfid.begin();;
}

void loop(){

	// Look for new cards
	uint8_t data[MAX_LEN];
	int status = rfid.requestTag(MF1_REQIDL, data);
	uint8_t serial[5];
	printf("ahovdfvsdj\n");
	if (status == MI_OK) {
		printf("tag detected\n ");
		printf("type %x ,%x\n",data[0],data[1]);

		// calculate the anti-collision value for the currently detected
		// tag and write the serial into the data array.
		status = rfid.antiCollision(data);
		memcpy(serial, data, 5);
		printf("The serial nb of the tag is: ");
		for(uint8_t i = 0; i < 3; i++) {
		  printf("%x,",serial[i]);
		}
		printf("%x\n",serial[3]);

	}
	Thread::wait(1000);
}



