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

DigitalOut pinRst(WIFI_RST);
DigitalOut pinGP0(WIFI_GPIO0);

InterruptIn btnUsr(USER_BUTTON);

bool mode = 0;

/* tlacitko se stisklo
 *
 * Postup update:
 * 1) napájení trvale připojené
 * 2) Zapojit RST na GND, poté GPIO0 na GND
 * 3) Odpojit (odzemnit) RST do vzduchu, nebo na 3V3, poté odpojit GPIO0 od země
 * 4) start v upgradovací utilitě
 * Normálně je GPIO ve vzduchu, reset v log. 1
 */
void btn_rise(){

	if(mode){
		ledRed = 0;

		pinGP0 = 1;
		pinRst = 1;

		pc.printf("***********************************\n");
		pc.printf("* ESP je nyni v normalnim rezimu\n");
		pc.printf("***********************************\n");

	} else {
		ledRed = 1;

		pinRst = 0;
		wait_ms(100);
		pinGP0 = 0;
		wait_ms(100);
		pinRst = 1;
		wait_ms(100);
		pinGP0 = 1;

		pc.printf("***********************************\n");
		pc.printf("* ESP je nyni v PROGRAMOVACIM REZIMU\n");
		pc.printf("***********************************\n");
	}

	mode = !mode;

}

int main() {

	pc.baud(115200);
	wifi.baud(115200);

	pinGP0 = 1;
	pinRst = 1;

	pc.printf("Start PC\n");
	wifi.printf("Start WIFI\n");

	// tlacitko je default pull down
	// pokud se stiskne, nastane na pinu 1
	// pokud se pusti, nastane na pinu 0

	// tlacitko se stisklo
	btnUsr.rise(&btn_rise);

	pc.printf("***********************************\n");
	pc.printf("* ESP je nyni v normalnim rezimu\n");
	pc.printf("***********************************\n");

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
