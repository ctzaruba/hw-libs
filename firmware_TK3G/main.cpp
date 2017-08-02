#include "byzance.h"
#include "Connector.h"

Serial		garfield(PC_6, PC_7); // tx, rx
Serial		yoda(PB_6, PB_7); // tx, rx
Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

Connector	connector(&yoda);

void pre_init(){

	ByzanceLogger::init(&pc);

	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

	pc.baud(115200);
}

void init(){

    pc.printf("FIRMWARE TK3G\n");

}

void loop(){

}



