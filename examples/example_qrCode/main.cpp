#include "byzance.h"
#include "BitBuffer.h"
#include "QrCode.h"
#include "OledDisplaySSD1322.h"
#include <iostream>

using std::uint8_t;
using qrcodegen::QrCode;
using qrcodegen::QrSegment;

OledDisplaySSD1322 *oledDisplay;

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
static void printQr(const QrCode &qr);



// Prints the given QrCode object to the console.
static void printQr(const QrCode &qr) {
	int border = 3;
	oledDisplay->drawRect(4,4,54,52,255,255);// draws a background rectangle
	oledDisplay->setColumn(0,62);// sets Columns for 57+border x 57+border
	oledDisplay->setRow(1,63); // sets Rows for 57+border x 57+border
	oledDisplay->writeRAM();

	for (int y = -border; y < qr.getSize() + border; y++) {
		for (int x = -border; x < qr.getSize() + border; x++) {
			(qr.getModule(x, y) ? to_computer("##"): to_computer("  "));
			(qr.getModule(x, y) ? oledDisplay->sendData(0x00) : oledDisplay->sendData(0xFF));
		}
		to_computer("\n");
		oledDisplay->sendData(0xFF);
	}
	to_computer("\n");

}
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

	PinName MOSI = X14;
	PinName MISO = X12;
	PinName CLK = X10;
	PinName A0 = X00;
	PinName RST = X01;
	PinName CS = X02;

	oledDisplay= new OledDisplaySSD1322(MOSI, MISO, CLK, A0, RST, CS);

	oledDisplay->init();// Init sequence

	const char *text = "http://www.byzance.cz";// User-supplied text, for version 10 and errCorLvl = LOW text must be maximum 271 characters
	const QrCode::Ecc errCorLvl = QrCode::Ecc::LOW;  // Error correction level
	const int version=10; // to unfix the size of the QrCode version set this value to 0 and the code will calculate the most suitable size

	// Make and print the QR Code symbol
	const QrCode qr = QrCode::encodeText(text, errCorLvl, version);
	printQr(qr);

}

void loop(){

	ThisThread::sleep_for(500);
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
