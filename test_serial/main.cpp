//#include "byzance.h"
//#include "LowpanBR.h"
#include "mbed.h"

Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

DigitalOut ledRed(LED_RED);

int i = 0;

int main() {
	pc.baud(115200);
    pc.printf("Hello world from serial test\n");
    
	while(1){
		ledRed = !ledRed;
		pc.printf("serial test = %d\n", i);
		wait_ms(500);
		i++;
	}
}



