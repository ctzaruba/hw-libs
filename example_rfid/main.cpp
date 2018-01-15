#include "byzance.h"
#include "MFRC522_I2C.h"

//initiate I2C for RC522
//MFRC522 rfid(X07,X06,X15);//MFRC522    RfChip   (X14, X12, X10, X08, X04);
//zdroj https://github.com/ljos/MFRC522

MFRC522_I2C    RfChip(X07, X06, X15);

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
	ByzanceLogger::set_level(DEBUG_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);
}

void ShowReaderDetails();

void init(){

	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));


	//rfid.begin();

	RfChip.PCD_Init();
	to_computer("RFchip init done\n");
	// Get the MFRC522 software version
	uint8_t v = RfChip.PCD_ReadRegister(RfChip.VersionReg);
	to_computer("MFRC522 Software Version: 0x%02X", v);
	if (v == 0x91)
		to_computer(" = v1.0");
	else if (v == 0x92)
		to_computer(" = v2.0");
	else
		to_computer(" (unknown)");
	to_computer("\n");
	// When 0x00 or 0xFF is returned, communication probably failed
	if ((v == 0x00) || (v == 0xFF)) {
		to_computer("WARNING: Communication failure, is the MFRC522 properly connected?");
	}

	/*
	bool test;
	test = RfChip.PCD_PerformSelfTest();
	to_computer("self test = %d\n", test);
	*/

	/*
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
	*/


}

void loop(){

	nas_start:

	// Look for new cards
	if (!RfChip.PICC_IsNewCardPresent()){
		to_computer("karta neni present\n");
		wait_ms(500);
		goto nas_start;
	}

	to_computer("++++++++++++++++++++\n");
	to_computer("++++++++++++++++++++\n");
	to_computer("++++++++++++++++++++\n");
	to_computer("karta !!JE!! present\n");
	to_computer("++++++++++++++++++++\n");
	to_computer("++++++++++++++++++++\n");
	to_computer("++++++++++++++++++++\n");

	// Select one of the cards
	if (!RfChip.PICC_ReadCardSerial()){
		to_computer("nedari se cteni");
		wait_ms(500);
		goto nas_start;
	}

	to_computer("++++++++++++++++++++\n");
	to_computer("++++++++++++++++++++\n");
	to_computer("++++++++++++++++++++\n");
	to_computer("serial se nacetl\n");
	to_computer("++++++++++++++++++++\n");
	to_computer("++++++++++++++++++++\n");
	to_computer("++++++++++++++++++++\n");

	// Print Card UID
	printf("Card UID: ");
	for (uint8_t i = 0; i < RfChip.uid.size; i++)
	{
		to_computer(" %X02", RfChip.uid.uidByte[i]);
	}
	to_computer("\n\r");

	// Print Card type
	uint8_t piccType = RfChip.PICC_GetType(RfChip.uid.sak);
	to_computer("PICC Type: %s \n\r", RfChip.PICC_GetTypeName(piccType));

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


