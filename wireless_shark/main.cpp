#include "mbed.h"
#if 0
#include "Byzance.h"
#endif
#include "nrf905_mbed.h"
#include "ByzanceSpi.h"
#include "ByzanceLogger.h"
#include "ByzanceSpi.h"
#include "WirelessProtocol.h"

DigitalOut ledGreen(LED_GREEN);
DigitalOut ledRed(LED_RED);
DigitalOut ledSys(LED_SYS);

DigitalIn usrBtn(USER_BUTTON);

#define SGN_SENDER_SPI_ISR_RX		(0b01)
#define SGN_SENDER_UART_RX			(0x10)

Serial 								pc(SERIAL_TX, SERIAL_RX); 	// tx, rx
WirelessProtocol					* _base_nrf;
DeviceStateStructTypeDef			_my_id;
osThreadId 							main_thread_id;
Thread 								* base_thread;


volatile bool 						rx_incomming = 0;
char 								rx_buffer[128];
int  								rx_counter = 0;
volatile 							char c = 0;


void data_rx_finished(void){
	//SENDER("[SEN] data_rx_finished - signal set\n");
	osSignalSet(main_thread_id, SGN_SENDER_SPI_ISR_RX);
}

void received_char() {

	 pc.printf("rx uart.\n");


	c = pc.getc();

	if(c=='\n'){
		// terminacni nula na konci
		rx_buffer[rx_counter] = 0x00;
		osSignalSet(main_thread_id, SGN_SENDER_UART_RX);
	} else if(c=='\r') {
		// ignoruje \r
	} else {
		rx_buffer[rx_counter] = c;
		rx_counter++;
	}
}



void state_machine(void){
	 pc.printf("State machine started\n");

	while(true){
		_base_nrf->get_base()->state_machine();	// Beh nejnizsi vrstvy protokolu.
		Thread::wait(1);
	}
}




int main(int argc, char* argv[]){
	UNUSED(argc);
	UNUSED(argv);

	main_thread_id = osThreadGetId();

	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_LOG);
	ByzanceLogger::enable_prefix(false);


	ledGreen = 1; ledRed = 1; ledSys = 1; Thread::wait(100);
	ledGreen = 0; ledRed = 0; ledSys = 0; Thread::wait(100);


    pc.baud(921600);	// u device vic nefunguje !!!!
    pc.attach(&received_char);
    pc.printf("===================================\n");
    pc.printf("Hello world from wireless_shark\n");
    pc.printf("===================================\n");


	// 16 MHz XTAL / 4 -> 4 MHz clock
	HAL_RCC_MCOConfig(RCC_MCO, RCC_MCOSOURCE_HSE, RCC_MCO_DIV4);  // WRLSKIT HSE
	wait_ms(100);

	_my_id.my_short_id = SHORT_ID_BROADCAST;
	_my_id.radio_address = RADIO_NRF_ADDRESS_SERVICE;

	ByzanceSpi byz_spi(WRLS_MOSI, WRLS_MISO, WRLS_SCK);
	_base_nrf =  new WirelessProtocol(&byz_spi, PB_12, PA_3, PB_7, PA_2, PC_13, NC, NC, &_my_id);	// WRLSKIT - PA_1
	//_plus_nrf = new ProtocolPlus<WirelessProtocol>(_base_nrf, ITF_NRF);					// Y3 = dir yoda + exp. board
	_base_nrf->attach_dr_callback(data_rx_finished);						// Callback nahoru, thread safe obluha ISR prijmu z NRF pres SPI
	_base_nrf->get_pckt()->_nrf905->config_SetRxAddress(_my_id.radio_address);
	_base_nrf->get_base()->set_my_radio_address(_my_id.radio_address);

	base_thread = new Thread(osPriorityNormal, 4096);
	base_thread->start(&state_machine);



	while(true){
		 // Pockam na dany signal.
		osEvent evt = Thread::signal_wait(1);

		// Obsluha vyzvedavani dat pres SPI z bezdratu.
		if (evt.value.signals & SGN_SENDER_SPI_ISR_RX)  {
		    pc.printf("Signal set.\n");
			_base_nrf->get_pckt()->data_ready();
			Thread::wait(2);								// todo bez wait a continue to nechodi - NRF cip se tvari, ze data posle, ale ve vzduchu nic neni
			continue;
		} /*else if (evt.value.signals & SGN_SENDER_UART_RX)  {
			_my_id.radio_address = (uint32_t)strtol(rx_buffer, NULL, 16);
			pc.printf("Address changed to 0x%08X\n", _my_id.radio_address);

			_base_nrf->get_pckt()->_nrf905->config_SetRxAddress(_my_id.radio_address);
			_base_nrf->get_base()->set_my_radio_address(_my_id.radio_address);
		}*/



		ledGreen	= !ledGreen;
		Thread::wait(500);
    }
}

