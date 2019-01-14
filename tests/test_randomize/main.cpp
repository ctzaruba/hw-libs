#include "byzance.h"
#include "mbedtls/entropy_poll.h"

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

unsigned int seed;
size_t len;

void init(){

	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

	to_computer("Random number generator test\n");
	to_computer("rand max = %d\n", RAND_MAX);

	/*
	 *  generate using rand()
	 */
	for(uint32_t i = 0; i<10; i++){
		to_computer("num_rand = %d\n", rand());
	}

	/*
	 *  generate using trng
	 */
	#ifdef MBEDTLS_ENTROPY_HARDWARE_ALT
	to_computer("hw entropy ENABLED\n");

	for(uint32_t i = 0; i<10; i++){
		mbedtls_hardware_poll(NULL, (unsigned char *) &seed, sizeof seed, &len);
		to_computer("num_trng = %u\n", seed);
	}
	#else
	to_computer("hw entropy DISABLED\n");
	#endif

	/*
	 * Speed comparison
	 */
	Timer t;

	t.start();

	to_computer("generate using rand()\n");
	t.start();

	for(uint32_t i = 0; i<1000000; i++){
		rand();
	}

	t.stop();

	to_computer("t = %d\n", t.read_ms());
	to_computer("generate using trng()\n");

	t.reset();
	t.start();

	for(uint32_t i = 0; i<1000000; i++){
		mbedtls_hardware_poll(NULL, (unsigned char *) &seed, sizeof seed, &len);
	}

	t.stop();

	to_computer("t = %d\n", t.read_ms());

}

void loop() {

	ThisThread::sleep_for(1000);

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
