#include "mbed.h"
#include "nrf905_mbed.h"
 
Serial pc(PA_9, PA_10); // tx, rx

//NRF905 Wireless(PB_5, PB_4, PB_3, PD_6, PD_3, PB_7, PD_5, PD_0, PD_7, PD_2);

//NRF905	   (mosi, miso,  sck,  csn,   ce,  pwr,  txe,   dr, am = NC, cd = NC);
NRF905 Wireless(PB_15, PB_14, PB_13, PB_12, PA_3, PB_7, PA_2, PC_13, PA_1);
 
uint32_t i = 0;

uint8_t conf[10];

uint8_t wrlsBuff[100];

void wireless_DR(NRF905_packet p) {
	pc.printf("Data: %s\n", p.data);
}

void wireless_AM() {
	pc.printf("AM ISR\n");
}

void wireless_CD() {
	pc.printf("CD ISR\n");
}

int main() {

	pc.baud(115200);

	HAL_RCC_MCOConfig(RCC_MCO, RCC_MCOSOURCE_HSI, RCC_MCO_DIV2);

	wait_ms(100);

	Wireless.attach_DR_interrupt(&wireless_DR);
	Wireless.attach_AM_interrupt(&wireless_AM);
	/*
	Wireless.attach_CD_interrupt(&wireless_CD);
	*/

	pc.printf("Hello World!\n");

	while(1){

		pc.printf("Sending:!\n");
		sprintf((char*)wrlsBuff,"Snt: pokus %03d\n", (int)i);

		// odesle pres wireless
		Wireless.tx_packet(wrlsBuff, (uint32_t)(strlen((char*)wrlsBuff)));

		pc.printf((char*)wrlsBuff);

		wait_ms(100);
		i++;
	}

}
