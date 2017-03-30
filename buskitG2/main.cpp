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
#include "ProtocolPlus.h"

#include "Watchdog.h"


InterruptIn 						button(USER_BUTTON);
Serial 								pc(SERIAL_TX, SERIAL_RX); // tx, rx
osThreadId 							main_thread_id;


DigitalOut 		*sys_led;	//(LED_ID_SYS);


ProtocolDriverBase			* _driver_rs485;
ProtocolBase				* _base_rs485;
DeviceStateStructTypeDef	* _my_id;

ProtocolPlus				* _plus_rs485;

Thread						*_thread_protocol;


//Watchdog * _wd;
uint8_t	pole[250];
uint32_t user_cntr = 0;
uint32_t user_amount = 5;


/* Vygeneruje testovaci data
* @param pucData
* @param ucLength - pocet dat v bytech
*/
void CreateDummyData(uint8_t* pucData, uint16_t uiLen) {
	for (uint16_t j = 0; j < uiLen; j++) {
		pucData[j] = (uint8_t) ('A') + j % 26;
	}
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
	}else{
		pc.printf("-------------\n");
		pc.printf((const char*)"Button pressed - SHORT.\n\r");

		user_cntr = 0;
		user_amount = 5;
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





void protocol_thread_run(void){
	pc.printf("Spoustim protocol thread..\n");
	while(true){
		uint32_t pom = _plus_rs485->lock((uint32_t) osWaitForever);
		if(pom != 0){
			pc.printf("Thread lock err=%d\n\n", pom);
			continue;
		}
		_plus_rs485->state_machine();
		_plus_rs485->unlock();

		Thread::wait(1);
	}
}






void user_rx_finished(const uint8_t * data, const uint16_t delka , const int16_t short_id){
	pc.printf("USER Rx finished: %d, 0x%02X\n", delka, short_id);
}
void user_tx_finished(const uint8_t * data, const uint16_t delka , const int16_t short_id){
	pc.printf("USER Tx finished: %d, 0x%02X\n", delka, short_id);
}
void user_tx_failed(const uint8_t * data, const uint16_t delka , const int16_t short_id){
	pc.printf("USER Tx failed: %d, 0x%02X\n", delka, short_id);
}
void enum_connection_change(const int16_t short_id){
	pc.printf("ENUM Connection changed: 0x%02X\n", short_id);
}


#include "ProtocolPlusEnum.h"
int main(int argc, char* argv[]){
	BYZANCE_UNUSED_ARG(argv);	BYZANCE_UNUSED_ARG(argc);
	main_thread_id = osThreadGetId();

	user_init();

	/*sys_led = new DigitalOut(LED_SYS, 0);
	_wd = new Watchdog();

	_wd->configure((float)10);
	_wd->service();*/

    Byzance::init();
    Byzance::connect();

    button.rise(&ButtonFunCall);

    char reset[20];
    //Byzance::_wd->caused_reset(reset);
    pc.printf("\nDuvod restartu: %s\n\n", reset);


    // ############################################################
    // ## Testovani low vrstvy protokolu - inicializace
    // ############################################################
	_driver_rs485 = new SerialPckt(PA_2, PA_3, 115200, PA_1);	// Vytvoreni HW instance s odesli/prijmi pckt
	_base_rs485 = new ProtocolBase(_driver_rs485, ITF_RS485);	// Instance obecne vrstvy protokolu nad danou HW instanci.
	_my_id = new DeviceStateStructTypeDef();					// Vytvorim my_id strkturu zarizeni
	_my_id->my_short_id = SHORT_ID_DEV_DEF;									// Definice meho vlastniho Short ID

	_driver_rs485->attach_working_pckt_buff(_base_rs485->get_working_buff());	// DO HW casti dam odkaz na buffer pro ukladani pcktu.
	_base_rs485->attach_my_short_id(_my_id);					// Prihodim odkaz na my_id strkturu.
	 pc.printf(":_base_rs485 inited.\n", reset);



	// ############################################################
	// ## Testovani PLUS vrstvy
	// ############################################################
	_plus_rs485 = new ProtocolPlus(_base_rs485);

	Thread::wait(500);


	_thread_protocol = new Thread(osPriorityNormal, 4096);
	_thread_protocol->start(&protocol_thread_run);


    // ############################################################
    // ## Testovani low vrstvy protokolu - vysilani
    // ########################## ##################################
    CreateDummyData(pole, 250);				// Vygenerovani dat.
    //_driver_rs485->send_pckt(pole, 120);	// Test driveru seriovky.
    //_base_rs485->send_data(pole, 120, 0xAA, false, true, 0);
   // _plus_rs485->send_user(pole, 128, 0xAA);

	// ############################################################
	// ## Testovani PLUS vrstvy
	// ############################################################
	 _plus_rs485 = new ProtocolPlus(_base_rs485);
	 _plus_rs485->attach_public_plus_user_callback_rx_finished(&user_rx_finished);
	 _plus_rs485->attach_public_plus_user_callback_tx_finished(&user_tx_finished);
	 _plus_rs485->attach_public_plus_user_callback_tx_failed(&user_tx_failed);

	 _plus_rs485->attach_public_plus_enum_callback_connection_change(&enum_connection_change);


    uint32_t i = 0;
    user_amount = 0;
    user_cntr = 0;
	while(true){
    	// Cekej na jakoliv signal.
    	osEvent evt = Thread::signal_wait(0, 1);

        if (evt.value.signals & SGN_MAIN_BTN)  {
        	 pc.printf("[SIGNAL] SGN_MAIN_BTN\n");
        	 ButtonExecute();
        }

        if((i % 25) == 0){
			if(user_cntr < user_amount){
				//int16_t ret = _base_rs485->send_data(pole, 128, 0xAA, false, true, k );

				uint32_t pom = _plus_rs485->lock((uint32_t) osWaitForever);
				if(pom != 0){
					pc.printf("Send lock err=%d\n\n", pom);
					continue;
				}

				int16_t ret = _plus_rs485->send_user(pole, 26*4, SHORT_ID_YODA);
				_plus_rs485->unlock();

				if(ret < 0){	// Test low lvl vrstvy protokolu
					//pc.printf("TID ERR=%d, %d\n", k, ret);
				}else{
					user_cntr++;
				}
			}
			//sys_led->write(sys_led->read() == 0 ? 1 : 0);
        }
        i++;
    };
}



