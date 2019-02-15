#include "byzance.h"
#include "WS2812.h"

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

struct strips_state {
	uint8_t		header; // padding to %32bit struct
	uint8_t		strip;	// strip number 0..2
	uint8_t		value;	// value 0/1
	uint8_t		effect;	// effect number 0..n
	uint32_t	color;	// color (6 bytes aligned to right)
};

Serial		nodemcu(X06, X07); // tx, rx

strips_state lamps;

bool send_update = 0;

// strip, value, effect, color
MESSAGE_INPUT(strip_input, INTEGER, INTEGER, INTEGER, INTEGER, {
    to_computer("received message input strip=%d, value=%d, effect=%d, color=0x%08X\n", (int)arg1, (int)arg2, (int)arg3, (unsigned int)arg4);

	lamps.strip		= arg1;
	lamps.value		= arg2;
	lamps.effect	= arg3;
	lamps.color		= arg4;

	send_update = 1;

});

// strip, value, effect, color
MESSAGE_OUTPUT(strip_output, INTEGER, INTEGER, INTEGER, INTEGER);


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

	nodemcu.baud(115200);

	// defaults
	lamps.header	= 0xAA;
	lamps.strip		= 0x00;
	lamps.value		= 0x00;
	lamps.effect	= 0x00;
	lamps.color		= 0x000000;

	t.start();

}

void loop(){

	if(t.read_ms()>5000){
		to_computer("ip=%s\n", Byzance::get_ip_address());

		/*
		lamps.effect = 3;
		lamps.color = rand()%0xFFFFFF;
		lamps.value = !lamps.value;
		send_update = true;
		*/

		t.reset();
	}

	/*
	 * send structure over UART to nodeMCU
	 */
	if(send_update){

		to_computer("updating color\n");

		uint8_t *p;
		p=(uint8_t *)&lamps;
		for(uint8_t i = 0; i<sizeof(strips_state); i++){
			nodemcu.putc(*p++);
		}

		/*
		 * Feedback
		 */
		// strip, value, effect, color
		strip_output(lamps.strip, lamps.value, lamps.effect, lamps.color);

		send_update = 0;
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


