#include "mbed.h"
//#include "Byzance.h"
#include "nrf905_mbed.h"
//#include "ByzanceSpi.h"

DigitalOut ledGreen(LED_GREEN);
DigitalOut ledRed(LED_RED);
DigitalOut ledSys(LED_SYS);

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

char tx_buffer[128];

int i = 0;

int main(int argc, char* argv[]){

	//NRF905(PinName mosi, PinName miso, PinName sck, PinName csn, PinName ce, PinName pwr, PinName txe, PinName dr, PinName am = NC, PinName cd = NC);

	//SPI spi(PB_15, PB_14, PB_13);
	HAL_RCC_MCOConfig(RCC_MCO, RCC_MCOSOURCE_HSE, RCC_MCO_DIV4);

	wait_ms(100);

	NRF905 wireless(PB_15, PB_14, PB_13, PB_12, PA_3, PB_7, PA_2, PC_13, PA_1);

    pc.baud(115200);

	while(true){

		sprintf(tx_buffer, "data %d\n", i);

		wireless.set_tx();
		wireless.tx_packet((uint8_t*)tx_buffer, strlen(tx_buffer));
		wireless.set_rx();

		i++;

		pc.printf("Poslal jsem data %s", tx_buffer);

		ledGreen	= !ledGreen;
		ledRed		= !ledRed;
		ledSys		= !ledSys;

		wait_ms(1000);
    }
}

