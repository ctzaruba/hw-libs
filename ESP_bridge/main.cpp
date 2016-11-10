/******************************************
 * README
 */

#include "mbed.h"

// Seriovka pro RPI
Serial pc(SERIAL_TX, SERIAL_RX);

// Seriovka pro wifinu
Serial wifi(WIFI_TX, WIFI_RX);

DigitalOut ledSys(LED_SYS);
DigitalOut ledRed(LED_RED);
DigitalOut ledGrn(LED_GRN);

int main() {

	pc.baud(115200);
	wifi.baud(115200);

	pc.printf("Start PC\n");
	wifi.printf("Start WIFI\n");

	while(1){
        if(pc.readable()) {
            wifi.putc(pc.getc());
            ledSys =! ledSys;
        }
        if(wifi.readable()) {
            pc.putc(wifi.getc());
            ledSys =! ledSys;
        }

	}
}
