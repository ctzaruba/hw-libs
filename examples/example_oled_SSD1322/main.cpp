#include "byzance.h"
#include "OledDisplaySSD1322.h"

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

uint8_t pix1 = 0;
uint8_t pix2 = 0;


OledDisplaySSD1322 *oledDisplay;


/*
 * Prototyp, který bude vybírat, kam se konzole vypisuje
 */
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


}

void loop(){
	for (int x=0;x<10;x++){
		for (int y=0;y<10;y++){
			oledDisplay->setPixel(x,y,pix1,pix2); // sets the value of two pixels, between 0 and 255
			ThisThread::sleep_for(50);
		}
	}
	if (pix1<255) pix1+=50;
	else pix1=0;
	pix2=pix1+50;

	char *str = "Byzance";
	oledDisplay->drawString(0,15,str,FONT_SIZE_8,20); // draws a string on the screen (x,y,string,size,color)
	oledDisplay->drawString(10,15,str,FONT_SIZE_16,120);// size can be 1 (5x8) or 2(5x16), color 0-255
	oledDisplay->drawString(30,15,str,FONT_SIZE_8,255);
	oledDisplay->drawCircle(20,5,5,255);  // draws a circle (x,y,radius,color)
	oledDisplay->drawRect(30,0,10,10,255,255); // draws a rectangle (x,y,width,height,color1,color2) two pixels at a time
	oledDisplay->drawRect(35,2,2,5,50,50);
	oledDisplay->drawLine(44,0,54,10,255);//draws a line (x1,y1,x2,y2,color)


	ThisThread::sleep_for(2000);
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
