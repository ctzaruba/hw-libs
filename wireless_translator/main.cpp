#include "mbed.h"
#if 0
#include "Byzance.h"
#endif
#include "nrf905_mbed.h"
#include "ByzanceSpi.h"
#include "ByzanceLogger.h"

#if defined(TARGET_BYZANCE_YODAG2)
	#include "yodaexpG2.h"
#endif

DigitalOut ledGreen(LED_GREEN);
DigitalOut ledRed(LED_RED);
DigitalOut ledSys(LED_SYS);

DigitalIn usrBtn(USER_BUTTON);

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

char tx_buffer[128];
int i = 0;

bool dr = 0;
bool am = 0;
bool cd = 0;

volatile bool rx_incomming = 0;
char rx_buffer[128];
int  rx_counter = 0;

volatile char c = 0;

uint32_t address = 0xE7E7E7E7;

void dr_callback(void);
void am_callback(void);
void cd_callback(void);

void dr_callback(void){
//	pc.printf("main: dr_callback\n");
	dr = 1;
}

void am_callback(void){
//	pc.printf("main: am_callback\n");
	am = 1;
}

void cd_callback(void){
//	pc.printf("main: cd_callback\n");
	cd = 1;
}

int main(int argc, char* argv[]){
	UNUSED(argc);
	UNUSED(argv);

	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_LOG);
	ByzanceLogger::enable_prefix(false);

#if defined(TARGET_BYZANCE_WRLSKITG2)
	HAL_RCC_MCOConfig(RCC_MCO, RCC_MCOSOURCE_HSE, RCC_MCO_DIV4);
#endif

	// u device vic nefunguje !!!!
    pc.baud(115200);
    //pc.attach(&received_char);

	wait_ms(100);

	ByzanceSpi byz_spi(WRLS_MOSI, WRLS_MISO, WRLS_SCK);
	//NRF905(		byz_spi,  csn, 		ce, 	 pwr, 	   txe, 	  dr);
	NRF905 wireless(&byz_spi, WRLS_CSN, WRLS_CE, WRLS_PWR, WRLS_TXEN, WRLS_DR, WRLS_AM);

	wireless.attach_DR_callback(&dr_callback);
	wireless.attach_AM_interrupt(&am_callback);
	wireless.attach_CD_interrupt(&cd_callback);

    pc.printf("\nHello world from wireless translator\n");

	while(true){

		// cte ze seriovky
		// z nejakeho duvodu pokud je zapnuty debugger, tak seriovka neskace do interruptu
		if(pc.readable()){
			c = pc.getc();

			if(c=='\n'){
				rx_incomming = 1;
				// terminacni nula na konci
				rx_buffer[rx_counter] = 0x00;
			} else if(c=='\r') {
				// ignoruje \r
			} else {
				rx_buffer[rx_counter] = c;
				rx_counter++;
			}
		}

		// prisly data ze seriovky, odeslu je pres bezdrat
		if(rx_incomming){
			if(usrBtn){
				address = (uint32_t)strtol(rx_buffer, NULL, 16);
				wireless.config_SetRxAddress(address);
				pc.printf("*** Address changed to 0x%08X\n", address);

			} else {
				pc.printf("*** Sending packet (addr=0x%08X) %s\n", address, rx_buffer);
				wireless.set_tx();
				wireless.tx_packet((uint8_t*)rx_buffer, strlen(rx_buffer), address);
				wireless.set_rx();
			}

			rx_incomming = 0;
			rx_counter = 0;

			ledGreen	= !ledGreen;
			ledRed		= !ledRed;
			ledSys		= !ledSys;
		}

		// prisly data z NRF, vyctu je z cipu a vypisu
		if(dr){
			NRF905_packet packet;
			wireless.rx_packet(packet.data, &packet.len);
			pc.printf("*** New packet, len = %d, data = %s\n", packet.len, packet.data);
			dr = 0;

			ledGreen	= !ledGreen;
			ledRed		= !ledRed;
			ledSys		= !ledSys;
		}
    }
}

