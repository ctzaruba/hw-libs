#include "byzance.h"

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

DigitalIn pir_out(X13);

void init(){   

	pc.baud(115200);

	pc.printf("Sensor initialised\n");

}

bool state_current = false;
bool state_previous = false;

void loop(){

	state_current = pir_out.read();

	if(state_current!=state_previous){

		if(state_current){
			pc.printf("motion detected\n");
		} else {
			pc.printf("motion ended\n");
		}

		state_previous = state_current;
	}


	ThisThread::sleep_for(10);

}
