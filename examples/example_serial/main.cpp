#include "byzance.h"

Serial	pc(SERIAL_TX, SERIAL_RX); // tx, rx

DigitalOut ledRed(LED_RED);

int i = 0;

void init(){
	pc.baud(115200);
    pc.printf("Hello world from serial test\n");
    
}

void loop(){
	ledRed = !ledRed;
	pc.printf("serial test = %d\n", i);
	i++;
	ThisThread::sleep_for(500);
}



