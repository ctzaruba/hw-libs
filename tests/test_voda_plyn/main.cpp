#include "byzance.h"

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

uint32_t tmp32 = 0;

bool measuring = 0;
ANALOG_OUTPUT(spotreba_blocko);
float spotreba = 0.0;
InterruptIn button(USR);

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

void start_measure(){
	spotreba = 1.0;
	spotreba_blocko(spotreba);
	measuring = true;
}

void end_measure(){
	measuring = false;
}

void init(){
	button.rise(&start_measure);
	button.fall(&end_measure);
	rand();
}

void loop(){
	rand();
	//if(measuring){
		spotreba = ((float)(rand()%500))/100.0;
		to_computer("measuring %f\n",spotreba);
		spotreba_blocko(spotreba);
	//}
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



