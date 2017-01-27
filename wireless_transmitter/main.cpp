#include "mbed.h"
#if 0
#include "Byzance.h"
#endif
#include "nrf905_mbed.h"
#include "ByzanceSpi.h"

#if defined(TARGET_BYZANCE_YODAG2)
	#include "yodaexpG2.h"
#endif

DigitalOut ledGreen(LED_GREEN);
DigitalOut ledRed(LED_RED);
DigitalOut ledSys(LED_SYS);

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

int main(int argc, char* argv[]){
	UNUSED(argc);
	UNUSED(argv);

#if defined(TARGET_BYZANCE_WRLSKITG2)
	HAL_RCC_MCOConfig(RCC_MCO, RCC_MCOSOURCE_HSE, RCC_MCO_DIV4);
#endif

	wait_ms(100);

	ByzanceSpi byz_spi(WRLS_MOSI, WRLS_MISO, WRLS_SCK);
	//NRF905(		byz_spi,  csn, 		ce, 	 pwr, 	   txe, 	  dr);
	NRF905 wireless(&byz_spi, WRLS_CSN, WRLS_CE, WRLS_PWR, WRLS_TXEN, WRLS_DR);

    pc.baud(921600);

    char tx_buffer[128];
    int i = 0;

    pc.printf("Hello world from wireless transmitter\n");

	while(true){

		#if defined(TARGET_BYZANCE_YODAG2)
			sprintf(tx_buffer, "YODAG2 test %d\n", i);
		#elif defined(TARGET_BYZANCE_WRLSKITG2)
			sprintf(tx_buffer, "WRLSKITG2 test %d\n", i);
		#else
			#error "undefined target in main.cpp"
		#endif

		wireless.tx_packet((uint8_t*)tx_buffer, strlen(tx_buffer));
		pc.printf("Poslal jsem data:%s", tx_buffer);
		i++;

		ledSys = !ledSys;

		wait_ms(1000);
    }
}

