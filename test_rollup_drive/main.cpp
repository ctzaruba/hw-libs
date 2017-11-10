#include "byzance.h"
#include "RollerDrive.h"


//PCA9536 expander(X07,X06);

RollerDrive roller;

//initiate AM2302 sensor
//DHT sensor(X10, AM2302);

int err;
#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif


void pre_init(){

#if BYZANCE_OVER_USB
	ByzanceLogger::init(&usb);
#else
	ByzanceLogger::init(&pc);
	pc.baud(115200);
#endif
	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);
}


void init(){
#if BYZANCE_OVER_USB
	usb.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	usb.printf("Waiting for init...\n");
	usb.printf("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
#else
    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Waiting for init...\n");
	pc.printf("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
#endif
	//printf("setting output returned %d\n",expander.set_all_outputs());;

	Thread::wait(1000);



	// Set all relay to off state
	/*for(uint8_t i = 0; i<4; i++){
		printf("setting val returned %d\n",expander.set_value(i,0));
		Thread::wait(5);
	}
	Thread::wait(200);



	printf("Realy R1: %d\n",expander.set_value(ROLLUP_TOP_RELAY_RUN,1));
	Thread::wait(200);

	printf("Realy R2: %d\n",expander.set_value(ROLLUP_TOP_RELAY_DIR,1));
	Thread::wait(200);

	printf("sRealy R3: %d\n",expander.set_value(ROLLUP_BOTTOM_RELAY_RUN,1));
	Thread::wait(200);

	printf("sRealy R3: %d\n",expander.set_value(ROLLUP_BOTTOM_RELAY_DIR,1));
	Thread::wait(4000);*/
}




void loop(){/*
	// One direction
	printf("Realy R3: %d\n",expander.set_value(ROLLUP_TOP_RELAY_DIR, 0));	Thread::wait(20);
	printf("Realy R3: %d\n",expander.set_value(ROLLUP_BOTTOM_RELAY_DIR, 0));	Thread::wait(20);

	// Start
	printf("Realy R1: %d\n",expander.set_value(ROLLUP_TOP_RELAY_RUN, 1));	Thread::wait(20);
	printf("Realy R1: %d\n",expander.set_value(ROLLUP_BOTTOM_RELAY_RUN, 1));	Thread::wait(20);
	Thread::wait(6000);

	// Stop
	printf("Realy R1: %d\n",expander.set_value(ROLLUP_TOP_RELAY_RUN, 0));	Thread::wait(20);
	printf("Realy R1: %d\n",expander.set_value(ROLLUP_BOTTOM_RELAY_RUN, 0));	Thread::wait(20);
	Thread::wait(2000);



	// Reverse rotation
	printf("Realy R3: %d\n",expander.set_value(ROLLUP_TOP_RELAY_DIR,1));	Thread::wait(20);
	printf("Realy R3: %d\n",expander.set_value(ROLLUP_BOTTOM_RELAY_DIR,1));	Thread::wait(20);

	// Start
	printf("Realy R1: %d\n",expander.set_value(ROLLUP_TOP_RELAY_RUN, 1));	Thread::wait(20);
	printf("Realy R1: %d\n",expander.set_value(ROLLUP_BOTTOM_RELAY_RUN, 1));	Thread::wait(20);
	Thread::wait(6000);

	// Stop
	printf("Realy R1: %d\n",expander.set_value(ROLLUP_TOP_RELAY_RUN, 0));	Thread::wait(20);
	printf("Realy R1: %d\n",expander.set_value(ROLLUP_BOTTOM_RELAY_RUN, 0));	Thread::wait(20);
	Thread::wait(2000);*/


	/*expander.set_value(0b00001111);
	Thread::wait(500);
	expander.set_value(0x00);
	Thread::wait(500);*/


	roller.run_forward();
	Thread::wait(6000);

	roller.stop();
	Thread::wait(3000);

	roller.run_backward();
	Thread::wait(6000);

	roller.stop();
	Thread::wait(3000);
}



