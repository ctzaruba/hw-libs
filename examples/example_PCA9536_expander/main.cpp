#include "byzance.h"
#include "PCA9536.h"

PCA9536 expander(X07, X06);

Serial	pc(SERIAL_TX, SERIAL_RX);

void init(){

    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Waiting for init...\n");
	pc.printf("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

}

void loop(){
	for(uint8_t i = 0; i<4; i++){
		pc.printf("setting val returned %d\n", expander.set_value(i, 0));
		ThisThread::sleep_for(2000);
		pc.printf("setting val returned %d\n", expander.set_value(i, 1));
		ThisThread::sleep_for(2000);
	}
}



