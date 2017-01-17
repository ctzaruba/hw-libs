/*
 * main.cpp
 *
 *  Created on: 27. 7. 2016
 *      Author: Viktor
 */
#include "mbed.h"

// nasledujici 2 radky jsou urceny pouze pro interni debug byzance knihovny
/*
#include "ByzanceLogger.h"
#define MQTT_DEBUG 1
*/

#include "byzance.h"
#include "Serial.h"
#include "SerialBase.h"

InterruptIn 						button(USER_BUTTON);
Serial 								pc(SERIAL_TX, SERIAL_RX); // tx, rx
osThreadId 							main_thread_id;


#define THREAD_DEBUG 				0


/* Vygeneruje testovaci data
* @param pucData
* @param ucLength - pocet dat v bytech
*/
void CreateDummyData(uint8_t* pucData, uint16_t uiLen) {
	for (uint16_t j = 0; j < uiLen; j++) {
		pucData[j] = (uint8_t) ('A') + j % 26;
	}
}



bool poprve = true, toggle;
uint32_t adresa_new;

void ButtonExecute(void){
	uint8_t data[40];

	LedModule::set(LED_ID_RED, 1);
	wait_ms(500);

	pc.printf("-------------\n");
	if(button.read() == 1){
		pc.printf((const char*)"Button pressed - LONG.\n\r");

#if defined(TARGET_BYZANCE_WRLSKITG2)
		pc.printf((const char*)"Adresy:\n");
		pc.printf((const char*)"pckt_buff_array[0]=%p\n", &ByzanceCore::_sender->_base_nrf->_protocol->_transaction_struct->pckt_buff_array[0]);
		pc.printf((const char*)"pckt_buff_array[1]=%p\n", &ByzanceCore::_sender->_base_nrf->_protocol->_transaction_struct->pckt_buff_array[1]);
		pc.printf((const char*)"pckt_buff_working =%p\n", ByzanceCore::_sender->_base_nrf->_protocol->_transaction_struct->pckt_buff_working);
#endif

		LedModule::set(LED_ID_SYS, LED_CODE_CONNECTION_LOST);
	}else{
		pc.printf("-------------\n");
		pc.printf((const char*)"Button pressed - SHORT.\n\r");

		/* ByzanceCore::_sender->_base_nrf->get_pckt()->_nrf905->config_SetRxAddress(0xe7e7e857);
		wait_ms(1);
		ByzanceCore::_sender->_plus_nrf->send_beacon(0xABCD, 1);*/

		/*for (int i = 0; i < 10; i++) {
			sprintf((char *)data, "Pokusny string NRF %d.\n", i);
			//ByzanceCore::_sender->_base_nrf->send_data(data, 32, 0, false, false);
			ByzanceCore::_sender->_base_nrf->get_pckt()->_nrf905->tx_packet(data, strlen((char *)data), 0xE7E7E7E7);
			//pc.printf((char *)data);
			wait_us(450);
		}*/


		LedModule::set(LED_ID_SYS, LED_CODE_DISCONNECTED);
		pc.printf((const char*)"Device state = %s (%d), my_id=0x%02X\n", ByzanceCore::_sender->print_state(), ByzanceCore::_sender->get_state(), ByzanceCore::_sender->_my_id.my_short_id);
	}


	pc.printf((const char*)"Button exit.\n\r");
	pc.printf("-------------\n");
	LedModule::set(LED_ID_RED, 0);
}




void user_init(void){
	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

/*#if defined(TARGET_BYZANCE_WRLSKITG2)
    pc.baud(460800);
#else*/
    pc.baud(921600);
//#endif

    pc.printf("Welcome to DEVICE (%s).\n\n", __TIME__);
    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Firmware build ID is %s\n", TOSTRING(__BUILD_ID__));
    // verze společné knihovny ByzanceCore
    pc.printf("%10s: %d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_SUBMINOR);
    // verze specifické knihovny podle typu targetu
    pc.printf("%10s: %d.%d.%d;\n", (char*)BYZANCE_LIB_NAME, (unsigned int)BYZANCE_LIB_VERSION_MAJOR, (unsigned int)BYZANCE_LIB_VERSION_MINOR, (unsigned int)BYZANCE_LIB_VERSION_SUBMINOR);
    pc.printf("get_chip_hash = 0x%08X\n", get_chip_hash());
}


void ButtonFunCall(void){
	osSignalSet(main_thread_id, SGN_MAIN_BTN);	// Vola se s ID obsluhujiciho threadu a ciselm signalu.
}




int main(int argc, char* argv[]){
	BYZANCE_UNUSED_ARG(argv);	BYZANCE_UNUSED_ARG(argc);

	main_thread_id = osThreadGetId();

	user_init();

    Byzance::init();
    Byzance::connect();

    button.rise(&ButtonFunCall);
    //button.mode(PullUp);


	while(true){
    	// Cekej na jakoliv signal.
    	osEvent evt = Thread::signal_wait(0, 2000);

        if (evt.value.signals & SGN_MAIN_BTN)  {
        	 pc.printf("[SIGNAL] SGN_MAIN_BTN\n");
        	 ButtonExecute();
        }


        	/*if(poprve){
        		adresa_new = 0xe7e7e7e7;//ByzanceCore::_sender->_my_id.radio_address;
        		//poprve = false;
        	}*/

        	/*if(toggle){
        		ByzanceCore::_sender->_base_nrf->get_pckt()->_nrf905->config_SetRxAddress(RADIO_NRF_ADDRESS_SERVICE);
        	    ByzanceCore::_sender->_my_id.radio_address = RADIO_NRF_ADDRESS_SERVICE;

        	    //wait_ms(3);
        	    //ByzanceCore::_sender->_base_nrf->get_pckt()->_nrf905->init_pins(RADIO_NRF_ADDRESS_SERVICE);
        		//toggle = false;
        	}else{
        		ByzanceCore::_sender->_base_nrf->get_pckt()->_nrf905->config_SetRxAddress(0xffffff05);
        		ByzanceCore::_sender->_my_id.radio_address = 0xffffff05;
        		//toggle = true;

        		//wait_ms(3);
           		//ByzanceCore::_sender->_base_nrf->get_pckt()->_nrf905->init_pins(0xffffff05);
        	}*/
        	/*
        	uint8_t tmpconf[40];
        	uint32_t len;
        	// precte celou konfiguraci fyzicky z chipu
        	ByzanceCore::_sender->_base_nrf->get_pckt()->_nrf905->read_config(tmpconf);
        	for (int var = 0; var < 10; var++) {
        		pc.printf("%02X, ", tmpconf[var]);
			}
        	pc.printf("\n");*/

        	/*uint8_t status = ByzanceCore::_sender->_base_nrf->get_pckt()->_nrf905->read_status();
        	pc.printf("status = 0x%02X\n", status);*/

        	//ByzanceCore::_sender->_base_nrf->get_pckt()->_nrf905->rx_packet(tmpconf, &len);
        	//ByzanceCore::_sender->_base_nrf->get_pckt()->_nrf905->rx_packet(tmpconf, &len);
        	//ByzanceCore::_sender->_base_nrf->get_pckt()->_nrf905->rx_packet(tmpconf, &len);


#if defined(TARGET_BYZANCE_WRLSKITG2)
        	pc.printf("radio_address=0x%08X, short_id=0x%03X\n", ByzanceCore::_sender->_my_id.radio_address, ByzanceCore::_sender->_my_id.my_short_id);
#endif

#if THREAD_DEBUG
        else if (evt.value.signals & SGN_MAIN_SENDER)  {
        	pc.printf("[SIGNAL] SGN_MAIN_SENDER\n");
        }

        pc.printf("%s\n", Byzance::_spi->is_locked() == BYZ_SPI_BUSY ? "busy" : "free");
#endif
    };
}





#ifdef debug_blikani_test_module

#include "mbed.h"
#include "byzance.h"


Serial	pc(SERIAL_TX, SERIAL_RX); // tx, rx
uint32_t i = 0;

int main(int argc, char* argv[]){

	BYZANCE_UNUSED_ARG(argc);
	BYZANCE_UNUSED_ARG(argv);

	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_DEBUG);

	pc.baud(115200);
	pc.printf("LED Module test\n");


	LedModule::init();				// Init LED modulu.
	LedModule::set_speed(3);		// Nastvuje celkovou rychlost blikani.

	while(true) {
		LedModule::run();
		Thread::wait(20);

		if((i % 1000) == 0){
			LedModule::set(LED_ID_RED, 	0b1111110000);	// Nastav blikaci sekvenci pro RED LEDku.
			LedModule::set(LED_ID_GREEN,0b1111110000);					// Rozsvit LED a nech ji svitit
			LedModule::set(LED_ID_SYS, 	0b1111110000);
		} else if((i % 1000) == 500){
			LedModule::set(LED_ID_RED, 	0b10100000);	// Nastav blikaci sekvenci pro RED LEDku.
			LedModule::set(LED_ID_GREEN,0b10100000);// Rozsvit LED a nech ji svitit
			LedModule::set(LED_ID_SYS, 	0b10100000);
		}
		i++;

	}
}

#endif
