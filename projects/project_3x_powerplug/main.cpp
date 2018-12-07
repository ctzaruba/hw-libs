#include "byzance.h"
#include "WS2812.h"

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

bool lamp1 = false;
bool lamp2 = false;
bool lamp3 = false;

DigitalOut lamp1_pin(X03);
DigitalOut lamp2_pin(X05);
DigitalOut lamp3_pin(X07);

DIGITAL_INPUT(lamp_1, {
    lamp1 = true;
})

DIGITAL_INPUT(lamp_2, {
	lamp2 = true;
})

DIGITAL_INPUT(lamp_3, {
	lamp3 = true;
})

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

Timer t;

void init(){

	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

	t.start();

}

void loop(){

	if(t.read_ms()>1000){
		to_computer("ip=%s\n", Byzance::get_ip_address());
		t.reset();
	}

	if(lamp1){
		to_computer("lamp1 request\n");
		lamp1_pin = true;
		ThisThread::sleep_for(20);
		lamp1_pin = false;
		lamp1 = false;
	}

	if(lamp2){
		to_computer("lamp2 request\n");
		lamp2_pin = true;
		ThisThread::sleep_for(20);
		lamp2_pin = false;
		lamp2 = false;
	}

	if(lamp3){
		to_computer("lamp3 request\n");
		lamp3_pin = true;
		ThisThread::sleep_for(20);
		lamp3_pin = false;
		lamp3 = false;
	}

	ThisThread::sleep_for(10);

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



