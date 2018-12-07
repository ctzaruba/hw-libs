#include "byzance.h"
#include "MFRC522.h"

#define BYZANCE_OVER_USB 1

void to_computer(const char* format, ...);

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

#define USE_RFID				1
#define USE_REED				1

#define I2C_FREQUENCY			100000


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

#if USE_RFID
MFRC522		RfChip(Y20, Y21, I2C_FREQUENCY);
char rfid_buffer[24];
char tmp_buff[4];
#endif

#if USE_REED
InterruptIn reed(Y23);
bool reed_open		= false;
bool reed_changed	= false;
#endif

/*
 * RFID reader output
 */
MESSAGE_OUTPUT(blocko_rfid, STRING);

#if USE_REED
void reed_fall();
void reed_rise();
#endif

void init(){

	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

// MFRC522
#if USE_RFID

	int rc = 0;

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

#if USE_REED
	//reed.fall(&reed_fall);
	//reed.rise(&reed_rise);
#endif

}

void loop(){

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

	if(reed_changed){

		if(reed_open){
			to_computer("CLV is open\n");
		} else {
			to_computer("CLV is closed\n");
		}

		reed_changed = false;
	}

	ThisThread::sleep_for(100);
}

#if USE_REED
void reed_fall(){
	reed_open		= false;
	reed_changed	= false;
}

void reed_rise(){
	reed_open	 = true;
	reed_changed = true;
}
#endif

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



