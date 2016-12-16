/*
 * main.cpp
 *
 *  Created on: 27. 7. 2016
 *      Author: Viktor
 */


#include "mbed.h"
//#include "rtos.h"

//#include "byzance.h"
//#include "Serial.h"
//#include "SerialBase.h"

DigitalOut ledGreen(LED_GREEN);
DigitalOut ledRed(LED_RED);
DigitalOut ledSys(LED_SYS);

DigitalOut pin(X01);

InterruptIn 						button(USER_BUTTON);
//Serial 								pc(SERIAL_TX, SERIAL_RX); // tx, rx

Serial *serial;

void user_init(void){
	//ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	//ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	//ByzanceLogger::enable_prefix(false);

    //pc.baud(921600);

    //pc.printf("Welcome to DEVICE (%s).\n\n", __TIME__);

    /*
    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Firmware build ID is %s\n", TOSTRING(__BUILD_ID__));
    // verze společné knihovny ByzanceCore
    pc.printf("%10s: %d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_SUBMINOR);
    // verze specifické knihovny podle typu targetu
    pc.printf("%10s: %d.%d.%d;\n", (char*)BYZANCE_LIB_NAME, (unsigned int)BYZANCE_LIB_VERSION_MAJOR, (unsigned int)BYZANCE_LIB_VERSION_MINOR, (unsigned int)BYZANCE_LIB_VERSION_SUBMINOR);
    */
}


int main(int argc, char* argv[]){
	//BYZANCE_UNUSED_ARG(argv);	BYZANCE_UNUSED_ARG(argc);

	//user_init();

	serial = new Serial(SERIAL_TX, SERIAL_RX);

	serial->baud(921600);
	//pc.baud(921600);

    //Byzance::init();
    //Byzance::connect();

    //button.rise(&ButtonFunCall);
    //button.mode(PullUp);

    int i = 0;
    pin = 0;

	serial->printf("Borys\n");

	for(i=0; i<45; i++){
		uint32_t app_data = *(uint32_t *)(0x20000000 + 4*i);
		serial->printf("%i = 0x%08X\n", i, app_data);
	}

	while(true){

		//pc.printf("Borys\n");

		ledSys = !ledSys;
		pin = !pin;


        i++;
        //Thread::wait(200);
        wait_ms(100);
    }
}

