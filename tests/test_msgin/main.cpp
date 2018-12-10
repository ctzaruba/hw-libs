#include "byzance.h"

#define NUMBER_OF_MESSAGES		1000 // number of messages in each test
#define TEST_DELAY				15000 // delay between tests in ms

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

void to_computer(const char* format, ...);

MESSAGE_INPUT(test_msg_str, STRING, {
	to_computer("received message string %s\n", arg1);
});


MESSAGE_INPUT(test_msg_int, INTEGER, {
	to_computer("received message int %d\n", arg1);
});

ANALOG_INPUT(test_anal, {
	to_computer("test_anal val = %f\n", value);
});

DIGITAL_INPUT(test_dig, {
	to_computer("test_dig val = %d\n", value);
});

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

}

uint32_t tmp32 = 0;

void loop(){

	ThisThread::sleep_for(1000);

	to_computer("ip=%s\n", Byzance::get_ip_address());

	Byzance::get_uptime(&tmp32);
	to_computer("uptime=%d\n", tmp32);

	Byzance::get_connected_time(&tmp32);
	to_computer("connected=%d\n", tmp32);

	char fullid[128];
	get_fullid(fullid);
	to_computer("full id = %s\n", fullid);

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



