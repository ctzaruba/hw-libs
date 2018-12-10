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
void connection_changed(client_status_t status);

Timer t;

DIGITAL_OUTPUT(test_d_output);
ANALOG_OUTPUT(test_a_output);
MESSAGE_OUTPUT(test_m_output, STRING);

int sent_ok = 0;

char test_msg_long[] = "THIS IS SOME VERY VERY VERY VERY LOOOOOOOOOOOOOOOOOOOONG SENTENCE. Lorem ipsum dolor sit amet, consectetur adipiscing elit. Vivamus fringilla nunc lorem, non scelerisque ante mattis congue. In ut bibendum urna, vitae bibendum enim. Suspendisse vulputate nunc vitae magna lobortis, a porttitor orci blandit. Proin aliquam convallis vulputate. Curabitur blandit finibus viverra. Ut eget finibus metus. Pellentesque aliquam nulla velit, sed imperdiet odio iaculis sit amet. Maecenas eleifend viverra scelerisque. Praesent vestibulum nisl in orci gravida blandit. Interdum et malesuada fames ac ante ipsum primis in faucibus. Pellentesque leo sapien, posuere ac sollicitudin eget, ultricies eu elit. Sed feugiat risus lorem, nec congue massa fringilla eget. Nam vulputate congue leo.";
char test_msg_short[] = "THIS IS SOME SHORTER SENTENCE. Lorem ipsum dolor sit amet, consectetur adipiscing elit. Vivamus fringilla nunc lorem, non scelerisque ante mattis congue. In ut bibendum urna, vitae bibendum enim. Suspendisse vulputate nunc vitae magna lobortis, a porttitor orci blandit. Proin aliquam convallis vulputate. Curabitur blandit finibus viverra. Ut eget finibus metus. Pellentesque aliquam nulla velit, sed imperdiet odio iaculis sit amet. Maecenas eleifend viverra scelerisque. Praesent vestibulum nisl in orci gravida blandit. ";

client_status_t connection_status = CLIENT_CONNECTION_STATUS_DISCONNECTED;

Thread thread1;
Thread thread2;

void thread1_function() {

	Timer t1;
	int sent_ok_1 = 0;
	int rc1 = 0;

	t1.start();

	for(uint32_t i = 0; i<NUMBER_OF_MESSAGES; i++){

		rc1 = test_m_output(test_msg_long);
		if(!rc1){
			sent_ok_1++;
		} else {
			to_computer("msg %d (thread1) failed\n", i);
		}

		if(i%100==0){
			 to_computer("Test 5 (thread1) control time %d\n", t1.read_ms());
		}

		//ThisThread::sleep_for(1);

	}

	t1.stop();

	to_computer("Test 5 (thread1) done. Took %d ms. \n", t1.read_ms());
	if(sent_ok_1==NUMBER_OF_MESSAGES){
		to_computer("All messages (thread1) delivered successfully\n");
	} else {
		to_computer(">>>> %d messages from %d messages (thread1) FAILED!!!!\n", NUMBER_OF_MESSAGES-sent_ok_1, NUMBER_OF_MESSAGES);
	}

	thread1.terminate();
}

void thread2_function() {

	Timer t2;
	int sent_ok_2 = 0;
	int rc2 = 0;

	t2.start();

	for(uint32_t i = 0; i<NUMBER_OF_MESSAGES; i++){

		rc2 = test_m_output(test_msg_long);
		if(!rc2){
			sent_ok_2++;
		} else {
			to_computer("msg %d (thread2) failed\n", i);
		}

		if(i%100==0){
			 to_computer("Test 5 (thread2) control time %d\n", t2.read_ms());
		}

		//ThisThread::sleep_for(1);

	}

	t2.stop();

	to_computer("Test 5 (thread2) done. Took %d ms. \n", t2.read_ms());
	if(sent_ok_2==NUMBER_OF_MESSAGES){
		to_computer("All messages (thread2) delivered successfully\n");
	} else {
		to_computer(">>>> %d messages from %d messages (thread2) FAILED!!!!\n", NUMBER_OF_MESSAGES-sent_ok_2, NUMBER_OF_MESSAGES);
	}

	thread2.terminate();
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

    Byzance::attach_client_connection_changed(&connection_changed);


    while(connection_status!=CLIENT_CONNECTION_STATUS_CONNECTED){
    	to_computer("Waiting for connection\n");
    	ThisThread::sleep_for(1000);
	}

	// wait a few seconds
	// broker and ioda needs some time to settle down after connection
    to_computer("Connected! Tests are going to start in %d ms\n", TEST_DELAY);
    ThisThread::sleep_for(TEST_DELAY);

    /*
     * TEST 1
     */
    to_computer("********************************************************************\n");
    to_computer("TEST 1\n");
    to_computer("This test sends %d digital output values via MQTT\n", NUMBER_OF_MESSAGES);
    to_computer("Starting now...\n");

	t.start();

	int rc = 0;

	for(uint32_t i = 0; i<NUMBER_OF_MESSAGES; i++){

		rc = test_d_output(1);
		if(!rc){
			sent_ok++;
		}

		if(i%100==0){
			 to_computer("Test 1 control time %d\n", t.read_ms());
		}

	}

	t.stop();

	to_computer("Test 1 done. Took %d ms. \n", t.read_ms());
	if(sent_ok==NUMBER_OF_MESSAGES){
		to_computer("All messages delivered successfully\n");
	} else {
		to_computer(">>>> %d messages from %d messages FAILED!!!!\n", NUMBER_OF_MESSAGES-sent_ok, NUMBER_OF_MESSAGES);
	}
	to_computer("********************************************************************\n");

	to_computer("Waiting %d ms for the next test\n", TEST_DELAY);

	// wait a few seconds
	// broker needs some time to flush log buffers
	ThisThread::sleep_for(TEST_DELAY);

	t.reset();
	sent_ok = 0;

   /*
	* TEST 2
	*/
	to_computer("********************************************************************\n");
	to_computer("TEST 2\n");
	to_computer("This test sends %d analog output values via MQTT\n", NUMBER_OF_MESSAGES);
	to_computer("Starting now...\n");

	t.start();

	for(uint32_t i = 0; i<NUMBER_OF_MESSAGES; i++){

		rc = test_a_output(1.0);
		if(!rc){
			sent_ok++;
		}

		if(i%100==0){
			 to_computer("Test 2 control time %d\n", t.read_ms());
		}

	}

	t.stop();

	to_computer("Test 2 done. Took %d ms. \n", t.read_ms());
	if(sent_ok==NUMBER_OF_MESSAGES){
		to_computer("All messages delivered successfully\n");
	} else {
		to_computer(">>>> %d messages from %d messages FAILED!!!!\n", NUMBER_OF_MESSAGES-sent_ok, NUMBER_OF_MESSAGES);
	}
	to_computer("********************************************************************\n");

	to_computer("Waiting %d ms for the next test\n", TEST_DELAY);

	// wait a few seconds
	// broker needs some time to flush log buffers
	ThisThread::sleep_for(TEST_DELAY);

	t.reset();
	sent_ok = 0;

	/*
	 * TEST 3
	 */
	to_computer("********************************************************************\n");
	to_computer("TEST 3\n");
	to_computer("This test sends %d SHORT message output values via MQTT\n", NUMBER_OF_MESSAGES);
	to_computer("Each message is %d bytes long.\n", strlen(test_msg_short));
	to_computer("Starting now...\n");

	t.start();

	for(uint32_t i = 0; i<NUMBER_OF_MESSAGES; i++){

		rc = test_m_output(test_msg_short);
		if(!rc){
			sent_ok++;
		}

		if(i%100==0){
			 to_computer("Test 3 control time %d\n", t.read_ms());
		}

	}

	t.stop();

	to_computer("Test 3 done. Took %d ms. \n", t.read_ms());
	if(sent_ok==NUMBER_OF_MESSAGES){
		to_computer("All messages delivered successfully\n");
	} else {
		to_computer(">>>> %d messages from %d messages FAILED!!!!\n", NUMBER_OF_MESSAGES-sent_ok, NUMBER_OF_MESSAGES);
	}

	int size = strlen(test_msg_short)*NUMBER_OF_MESSAGES;

	// size in bytes; time in miliseconds is divided by 1000 because we want speed in bytes per second
	float speed = (float)size/(float)(t.read_ms()/1000.0);
	// bytes to kilobytes
	speed/=1024.0;

	to_computer("Sent %d bytes. Speed was = %f kB/s\n", size, speed);


	to_computer("Waiting %d ms for the next test\n", TEST_DELAY);

	// wait a few seconds
	// broker needs some time to flush log buffers
	ThisThread::sleep_for(TEST_DELAY);

	t.reset();
	sent_ok = 0;

    /*
     * TEST 4
     */
    to_computer("********************************************************************\n");
    to_computer("TEST 4\n");
    to_computer("This test sends %d LONG message output values via MQTT\n", NUMBER_OF_MESSAGES);
    to_computer("Each message is %d bytes long.\n", strlen(test_msg_long));
    to_computer("Starting now...\n");

	t.start();

	for(uint32_t i = 0; i<NUMBER_OF_MESSAGES; i++){

		rc = test_m_output(test_msg_long);
		if(!rc){
			sent_ok++;
		}

		if(i%100==0){
			 to_computer("Test 4 control time %d\n", t.read_ms());
		}

	}

	t.stop();

	to_computer("Test 4 done. Took %d ms. \n", t.read_ms());
	if(sent_ok==NUMBER_OF_MESSAGES){
		to_computer("All messages delivered successfully\n");
	} else {
		to_computer(">>>> %d messages from %d messages FAILED!!!!\n", NUMBER_OF_MESSAGES-sent_ok, NUMBER_OF_MESSAGES);
	}

	size = strlen(test_msg_long)*NUMBER_OF_MESSAGES;

	// size in bytes; time in miliseconds is divided by 1000 because we want speed in bytes per second
	speed = (float)size/(float)(t.read_ms()/1000.0);
	// bytes to kilobytes
	speed/=1024.0;

	to_computer("Sent %d bytes. Speed was = %f kB/s\n", size, speed);


	to_computer("Waiting %d ms for the next test\n", TEST_DELAY);

	// wait a few seconds
	// broker needs some time to flush log buffers
	ThisThread::sleep_for(TEST_DELAY);

	t.reset();
	sent_ok = 0;


    /*
     * TEST 5
     */
    to_computer("********************************************************************\n");
    to_computer("TEST 5\n");
    to_computer("This test sends %d LONG message output values via MQTT - from two threads simultaneously\n", NUMBER_OF_MESSAGES);
    to_computer("Each message is %d bytes long.\n", strlen(test_msg_long));
    to_computer("Starting now...\n");

    thread1.start(&thread1_function);
    thread2.start(&thread2_function);

    to_computer("*** ALL TESTS DONE ***\n");


}

void loop(){


	ThisThread::sleep_for(100);

}

void connection_changed(client_status_t status){

	connection_status = status;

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



