/*
 * main.cpp
 *
 *  Created on: 27. 7. 2016
 *      Author: Viktor
 */


#include "mbed.h"

// nasledujici 2 radky jsou urceny pouze pro interni debug byzance knihovny
/*
#include "ByzanceLogger.h"
#define MQTT_DEBUG 1
*/

#include "byzance.h"


DigitalOut		red(LED_RED);
DigitalOut		green(LED_GREEN);
DigitalOut 		sys(LED_SYS);
InterruptIn 	button(USER_BUTTON);

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx



void ButtonFunCall(void){
	red = !red;
	Thread::wait(200);
}


int main(int argc, char* argv[]){
    red = 1; green = 1; sys = 1;
    Thread::wait(200);
    red = 0; green = 0; sys = 0;

	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_DEBUG);

    pc.baud(115200);

    button.rise(&ButtonFunCall);



	pc.printf("Welcome to BuskitG2.r\n");


    while(true) {
    	sys = !sys;
    	pc.printf("Text %d\n\r", argc++);
        Thread::wait(100);
    }
}
