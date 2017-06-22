#include "byzance.h"

Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

// PWR_MEAS
AnalogIn	ain(PF_4);

#define MADARSKA_KONSTANTA 54.55

//USBSerial	usb(0x1f00, 0x2012, 0x0001, false);

// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
void pre_init(){

	ByzanceLogger::init(&pc);
	//ByzanceLogger::init(&usb);

	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

	pc.baud(115200);
}

void init(){

    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Version = %s%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
    pc.printf("Waiting for init...\n");
	pc.printf("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
	//printf("ahoj\n");
}

void loop(){

	pc.printf("pwr_meas=%3.3f% (V)\n", ain.read()*MADARSKA_KONSTANTA);
	//usb.printf("ahoj\n");
	Thread::wait(500);
}



