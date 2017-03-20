                                                                                                                                                                                                                                                                              /*
 * main.cpp
 *
 *  Created on: 27. 7. 2016
 *      Author: Viktor
 */
#include "mbed.h"
#include "byzance.h"
#include "Serial.h"
//#include "byzance_faults.h"
#include "SerialPckt.h"
#include "ProtocolDriverBase.h"
#include "ProtocolBase.h"



InterruptIn 						button(USER_BUTTON);
Serial 								pc(SERIAL_TX, SERIAL_RX); // tx, rx
osThreadId 							main_thread_id;



ProtocolDriverBase			* _driver_rs485;
ProtocolBase				* _base_rs485;
DeviceStateStructTypeDef	* _my_id;

uint8_t	pole[500];


/*
 * Zaregistruju si analogové vstupy.
 * (to, co mi přijde z Blocka DO desky)
 * Budou vidět v Blocku.
 */
ANALOG_INPUT(blink_led, {
	pc.printf("ANALOG_INPUT: blink_led\n");
	LedModule::set(LED_ID_GREEN, (uint32_t) value);
	LedModule::set(LED_ID_RED, (uint32_t) value);
})

ANALOG_OUTPUT(anal_out);


/* Vygeneruje testovaci data
* @param pucData
* @param ucLength - pocet dat v bytech
*/
void CreateDummyData(uint8_t* pucData, uint16_t uiLen) {
	for (uint16_t j = 0; j < uiLen; j++) {
		pucData[j] = (uint8_t) ('A') + j % 26;
	}
}



void print_stack(void){
	pc.printf("********************************************\n");
	pc.printf("thread BYZANCE\n");
	pc.printf("stack size = %d\n", Byzance::get_stack_size());
	pc.printf("free stack = %d\n", Byzance::get_free_stack());
	pc.printf("used stack = %d\n", Byzance::get_used_stack());
	pc.printf("max stack = %d\n", Byzance::get_max_stack());
	pc.printf("********************************************\n");

/*	pc.printf("********************************************\n");
	pc.printf("thread SENDER\n");
	pc.printf("stack size = %d\n", ByzanceCore::_sender->_thread_sender->stack_size());
	pc.printf("free stack = %d\n", ByzanceCore::_sender->_thread_sender->free_stack());
	pc.printf("used stack = %d\n", ByzanceCore::_sender->_thread_sender->used_stack());
	pc.printf("max stack = %d\n", ByzanceCore::_sender->_thread_sender->max_stack());
	pc.printf("********************************************\n");*/
}




void ButtonExecute(void){
	LedModule::set(LED_ID_RED, 1);
	wait_ms(250);

	pc.printf("-------------\n");
	if(button.read() == 1){
		pc.printf((const char*)"Button pressed - LONG.\n\r");

		pc.printf((const char*)"Test volneho heapu\n\r");
		for (int var = 0; var < 10000; var++) {
			char * pom = (char *) malloc(16 * sizeof(char));

			if(pom == NULL){
				pc.printf("alokoval jsem %d Byte\n", 16*var);	break;
			}
		}
        // Vytisknout stack
        print_stack();
	}else{
		pc.printf("-------------\n");
		pc.printf((const char*)"Button pressed - SHORT - drobna zmena.\n\r");


		//pc.printf((const char*)"Device state = %s (%d), my_id=0x%02X\n", ByzanceCore::_sender->print_state(), ByzanceCore::_sender->get_state(), ByzanceCore::_sender->_my_id.my_short_id);
	}


	pc.printf((const char*)"Button exit.\n\r");
	pc.printf("-------------\n");
	LedModule::set(LED_ID_RED, 0);
}




void user_init(void){
	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);


    pc.baud(921600);

    pc.printf("Welcome to DEVICE (%s).\n\n", __TIME__);
    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Firmware build ID is %s\n", TOSTRING(__BUILD_ID__));
    // verze společné knihovny ByzanceCore
    pc.printf("%10s: %d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
    // verze specifické knihovny podle typu targetu
    //pc.printf("%10s: %d.%d.%d;\n", (char*)BYZANCE_LIB_NAME, (unsigned int)BYZANCE_LIB_VERSION_MAJOR, (unsigned int)BYZANCE_LIB_VERSION_MINOR, (unsigned int)BYZANCE_LIB_VERSION_SUBMINOR);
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

    char reset[20];
    Byzance::_wd->caused_reset(reset);
    pc.printf("\nDuvod restartu: %s\n\n", reset);


    // ############################################################
    // ## Testovani low vrstvy protokolu - inicializace
    // ############################################################
	_driver_rs485 = new SerialPckt(PA_2, PA_3, 115200, PA_1);	// Vytvoreni HW instance s odesli/prijmi pckt
	_base_rs485 = new ProtocolBase(_driver_rs485, ITF_RS485);	// Instance obecne vrstvy protokolu nad danou HW instanci.
	_my_id = new DeviceStateStructTypeDef();					// Vytvorim my_id strkturu zarizeni
	_my_id->my_short_id = 0xEE;									// Definice meho vlastniho Short ID

	_driver_rs485->attach_working_pckt_buff(_base_rs485->get_working_buff());	// DO HW casti dam odkaz na buffer pro ukladani pcktu.
	_base_rs485->attach_my_short_id(_my_id);					// Prihodim odkaz na my_id strkturu.

	 pc.printf(":_base_rs485 inited.\n", reset);

	Thread::wait(500);





    // ############################################################
    // ## Testovani low vrstvy protokolu - vysilani
    // ############################################################
    CreateDummyData(pole, 140);				// Vygenerovani dat.
   // _driver_rs485->send_pckt(pole, 140);	// Test driveru seriovky.

    int16_t tid;
    _base_rs485->send_data(pole, 120,0xAA, false, true, tid);	// Test low lvl vrstvy protokolu





	while(true){
    	// Cekej na jakoliv signal.
    	osEvent evt = Thread::signal_wait(0, 5);

        if (evt.value.signals & SGN_MAIN_BTN)  {
        	 pc.printf("[SIGNAL] SGN_MAIN_BTN\n");
        	 ButtonExecute();
        }

        // TODO nezapomenout volat state machine
        _base_rs485->state_machine();	// TODO nezapomenout volat state machine
        // TODO nezapomenout volat state machine


#if defined(TARGET_BYZANCE_WRLSKITG2)
		pc.printf("Short_id=0x%03X, state=%s (%d)\n", ByzanceCore::_sender->_my_id.my_short_id, ByzanceCore::_sender->print_state(), ByzanceCore::_sender->_my_id.state);
		pc.printf("NRF Tx address=0x%08X\n", ByzanceCore::_sender->_base_nrf->get_pckt()->get_nrf_tx_address());
		pc.printf("NRF Rx address=0x%08X\n", ByzanceCore::_sender->_base_nrf->get_pckt()->get_nrf_rx_address());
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
