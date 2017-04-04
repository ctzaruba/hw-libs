#include "byzance.h"

const char * get_byzance_build_id(void){
	return TOSTRING_BUILD_ID(__BUILD_ID__);
}

/*
 * This is for user implementation
 */
__weak void init(){

}

/*
 * This is for user implementation
 */
__weak void loop(){

}

/*
 * Real main
 */
int main(int argc, char* argv[]){
	BYZANCE_UNUSED_ARG(argc);
	BYZANCE_UNUSED_ARG(argv);

	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_LOG);
	ByzanceLogger::enable_prefix(false);

	//pc.baud(115200);

    Byzance::init();
    Byzance::connect();

    osThreadSetPriority(osThreadGetId(), osPriorityIdle);

    // init for user
    init();

    // Main loop
	while(true){

		// loop for user
		loop();
		Thread::yield();
    }
}
