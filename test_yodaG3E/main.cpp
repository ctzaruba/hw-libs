#include "byzance.h"

Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

BusOut conn_x(X00, X01, X02, X03, X04, X05, X06, X07, X08, X09, X10, X11, X12, X13, X14, X15);
BusOut conn_yleft(Y00, Y01, Y02, Y03, Y04, Y05, Y06, Y07, Y08, Y09, Y10, Y11, Y12);
BusOut conn_yright(Y13, Y14, Y15, Y16, Y17, Y18, Y19, Y20, Y21, Y22, Y23, Y24, Y25,	Y26);

void init(){

	pc.baud(115200);

    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Version = %s%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
    pc.printf("Waiting for init...\n");
	pc.printf("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

	pc.printf("*******************************\n");
	pc.printf("*       PINTEST YODAG3E        \n");
	pc.printf("*******************************\n");

}

void loop(){

	while(true){
		conn_x		= !conn_x;
		conn_yleft	= !conn_yleft;
		conn_yright	= !conn_yright;
		Thread::wait(1000);
		pc.printf("blink\n");
	}
}



