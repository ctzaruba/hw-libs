#include "byzance.h"
#include "MFRC522.h"

//initiate SPI for RC522
MFRC522    RfChip   (X14, X12, X10, X08, X04);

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
	usb.printf("Version = %c%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
	usb.printf("Waiting for init...\n");
	usb.printf("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
#else
    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Version = %c%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
    pc.printf("Waiting for init...\n");
	pc.printf("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
#endif

	RfChip.PCD_Init();
}

void loop(){

	// Look for new cards

	  while (true) {

	    // Look for new cards
	    if ( ! RfChip.PICC_IsNewCardPresent())
	    {
	      Thread::wait(500);
	      printf("card not present\n");
	      continue;
	    }
	    printf("card is present\n");
	    // Select one of the cards
	    if ( ! RfChip.PICC_ReadCardSerial())
	    {
	    	Thread::wait(500);
	    	printf("card not read\n");
	      continue;
	    }


	    // Print Card UID
	    pc.printf("Card UID: ");
	    for (uint8_t i = 0; i < RfChip.uid.size; i++)
	    {
	      printf(" %X02", RfChip.uid.uidByte[i]);
	    }
	    printf("\n\r");

	    // Print Card type
	    uint8_t piccType = RfChip.PICC_GetType(RfChip.uid.sak);
	    printf("PICC Type: %s \n\r", RfChip.PICC_GetTypeName(piccType));
	    Thread::wait(1000);
	  }
}



