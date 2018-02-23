#include "byzance.h"

Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

void init(){

	ByzanceLogger::init(&pc);
	pc.baud(115200);

}

void loop(){

	// tohle by nemělo zaseknout MCU
	while(true);
}



