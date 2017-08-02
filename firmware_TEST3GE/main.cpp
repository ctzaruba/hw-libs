#include "byzance.h"
#include "Connector.h"

Serial		tester(PB_6, PB_7); // tx, rx
Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

Connector	connector(&tester);

void pre_init(){

	ByzanceLogger::init(&pc);

	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

	pc.baud(115200);
}

void init(){

	pc.printf("FIRMWARE TEST_3GE\n");

}

void loop(){

}



