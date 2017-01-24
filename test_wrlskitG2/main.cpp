#include "mbed.h"
#if 0
#include "Byzance.h"
#endif
#include "nrf905_mbed.h"
#include "ByzanceSpi.h"

DigitalOut ledGreen(LED_GREEN);
DigitalOut ledRed(LED_RED);
DigitalOut ledSys(LED_SYS);

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

char tx_buffer[128];

int i = 0;

int main(int argc, char* argv[]){

	HAL_RCC_MCOConfig(RCC_MCO, RCC_MCOSOURCE_HSE, RCC_MCO_DIV4);

	wait_ms(100);

	ByzanceSpi byz_spi(WRLS_MOSI, WRLS_MISO, WRLS_SCK);
	//NRF905(		byz_spi,  csn, 		ce, 	 pwr, 	   txe, 	  dr);
	NRF905 wireless(&byz_spi, WRLS_CSN, WRLS_CE, WRLS_PWR, WRLS_TXEN, WRLS_DR);

    pc.baud(921600);

	while(true){

		sprintf(tx_buffer, "data %d\n", i);

		//wireless.set_tx();
		wireless.tx_packet((uint8_t*)tx_buffer, strlen(tx_buffer));
		//wireless.set_rx();

		i++;

		pc.printf("Poslal jsem data %s", tx_buffer);

		ledGreen	= !ledGreen;
		ledRed		= !ledRed;
		ledSys		= !ledSys;

		wait_ms(1000);
    }
}

