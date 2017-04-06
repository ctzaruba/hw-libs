#include "byzance_main.h"    

#include "mbed.h"

#include "Byzance_YODAG2.h"
#include "Byzance_DEVICEG2.h"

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
