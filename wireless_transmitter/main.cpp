#include "mbed.h"
#include "nrf905_mbed.h"

#if 0
#include "byzance.h"
#endif

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx YODA

DigitalOut ledSys(LED_SYS);
DigitalOut ledRed(LED_RED);
DigitalOut ledGrn(LED_GRN);

uint32_t i = 0;
uint8_t buffer_wireless[64];

/*
 * Data ready callback
 */
void wireless_DR(NRF905_packet p) {
	pc.printf("Data: %s\n", p.data);
}

/*
 * Address match callback
 */
void wireless_AM() {
	pc.printf("AM ISR\n");
}

/*
 * Carrier detect callback
 */
void wireless_CD() {
	pc.printf("CD ISR\n");
}

int main() {

	pc.baud(115200);

	ledSys = 1;

#if defined(TARGET_BYZANCE_WRLSKITG2)

	// 16 MHz XTAL / 4 -> 4 MHz clock
	HAL_RCC_MCOConfig(RCC_MCO, RCC_MCOSOURCE_HSE, RCC_MCO_DIV4);  // WRLSKIT HSE

	wait_ms(100);

	//NRF905       (mosi,  miso,  sck,   csn,   ce,   pwr,  txe,  dr,    am = NC, cd = NC);
	NRF905 Wireless(PB_15, PB_14, PB_13, PB_12, PA_3, PB_7, PA_2, PC_13, PA_1);

	pc.printf("Hello World from WRLSKITG2!\n");

#elif defined(TARGET_BYZANCE_YODAG2)

	// hodiny si aktualne bere z pripajeneho 16MHz krystalu na yodaexpG2

	//NRF905       (mosi, miso, sck, csn, ce,  pwr, txe,  dr,  am,  cd);
	NRF905 Wireless(Y17,  Y14,  Y16, Y15, Y11, Y19, Y08,  Y10, Y12); // YODA

	// address match a carrier detect ma fyzicky pripojeny jenom YODAG2
	Wireless.attach_AM_interrupt(&wireless_AM);
	// carrier detect je zbytecne pouzivat, furt vyskakuje pri jakemkoliv ruseni
	//Wireless.attach_CD_interrupt(&wireless_CD);

	pc.printf("Hello World from YODAG2!\n");

#else
	#error "Target is not supported."
#endif

	wait_ms(100);

	// data ready pin z NRF905 ma fyzicky pripojeny WRLSKITG2 i YODAG2
	Wireless.attach_DR_interrupt(&wireless_DR);

	while(1){

		#if defined(TARGET_BYZANCE_WRLSKITG2)
		pc.printf("Sending...\n");
		#elif defined(TARGET_BYZANCE_YODAG2)
		pc.printf("Sending...\n");
		#endif

		sprintf((char*)buffer_wireless,"Snt: pokus %03d\n", (int)i);

		// odesle pres wireless
		Wireless.tx_packet(buffer_wireless, (uint32_t)(strlen((char*)buffer_wireless)));

		pc.printf((char*)buffer_wireless);

		ledGrn = !ledGrn;

		wait_ms(100);
		i++;
	}

}
