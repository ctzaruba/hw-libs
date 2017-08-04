#include "byzance.h"
#include "LowpanBR.h"
#include "mbed.h"

Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
void pre_init(){
	ByzanceLogger::init(&pc);
	//ByzanceLogger::init(&usb);

	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(true);

	pc.baud(115200);
}

void init(){

    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    printf("Version = %s%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
    printf("Waiting for init...\n");
	//LowpanBR::init();		//staci jen nekde zavolat inicializaci + samozrejme include

}

void loop(){
	//LowpanBR::print_heap_info();
	pc.printf("ip=%s\n", Byzance::get_ip_address());
	Thread::wait(1000);
}





