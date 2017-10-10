#include "byzance_main.h"    

#include "mbed.h"

#include "YODA_general.h"
#include "Byzance_DEVICEG2.h"

/*
 * Special function which is called before everything
 * Used e.g for logger, because it needs to be enabled before Byzance::init() and connect
 */
__weak void pre_init(){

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

	UNUSED(argc);
	UNUSED(argv);

	EventQueue queue;

	pre_init();

    Byzance::init();
    Byzance::connect();

    osThreadSetPriority(osThreadGetId(), osPriorityNormal);

    // init for user
    init();

    // Main loop
	while(true){

		MAIN_TRACE("going to loop\n");

		// loop for user
		loop();

		Thread::yield();
    }
}
