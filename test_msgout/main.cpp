#include "byzance.h"

#define NUMBER_OF_MESSAGES 1000

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

void to_computer(const char* format, ...);

Timer t;

DIGITAL_OUTPUT(test_d_output);
MESSAGE_OUTPUT(test_m_output, STRING);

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

    Thread::wait(10000);

    to_computer("Test 1 = sending %d digital out messages\n", NUMBER_OF_MESSAGES);

	t.start();

	for(uint32_t i = 0; i<NUMBER_OF_MESSAGES; i++){
		test_d_output(1);
		if(i%100==0){
			 to_computer("Test 1 control time %d\n", t.read_ms());
		}
	}

	t.stop();

	to_computer("Test 1 done. Took %d ms\n", t.read_ms());

	t.reset();

    to_computer("Test 2 = sending %d message out messages\n", NUMBER_OF_MESSAGES);

	t.start();

	for(uint32_t i = 0; i<NUMBER_OF_MESSAGES; i++){
		test_m_output("THIS IS SOME VERY VERY VERY VERY LOOOOOOOOOOOOOOOOOOOONG SENTENCE. Lorem ipsum dolor sit amet, consectetur adipiscing elit. Vivamus fringilla nunc lorem, non scelerisque ante mattis congue. In ut bibendum urna, vitae bibendum enim. Suspendisse vulputate nunc vitae magna lobortis, a porttitor orci blandit. Proin aliquam convallis vulputate. Curabitur blandit finibus viverra. Ut eget finibus metus. Pellentesque aliquam nulla velit, sed imperdiet odio iaculis sit amet. Maecenas eleifend viverra scelerisque. Praesent vestibulum nisl in orci gravida blandit. Interdum et malesuada fames ac ante ipsum primis in faucibus. Pellentesque leo sapien, posuere ac sollicitudin eget, ultricies eu elit. Sed feugiat risus lorem, nec congue massa fringilla eget. Nam vulputate congue leo.");
		if(i%100==0){
			 to_computer("Test 2 control time %d\n", t.read_ms());
		}
	}

	t.stop();

	to_computer("Test 2 done. Took %d ms\n", t.read_ms());

	t.reset();

}

void loop(){


	Thread::wait(100);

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



