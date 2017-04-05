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
#include "Sender.h"

InterruptIn 		button(USER_BUTTON);
Serial 				pc(SERIAL_TX, SERIAL_RX); // tx, rx
osThreadId 			main_thread_id;


DigitalOut 			*sys_led;	//(LED_ID_SYS);


ProtocolDriverBase			* _driver_rs485;
ProtocolBase				* _base_rs485;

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

void ButtonFunCall(void){
	osSignalSet(main_thread_id, SGN_MAIN_BTN);	// Vola se s ID obsluhujiciho threadu a ciselm signalu.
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

/*
 * Producer točí stavovou mašinu
 */
void producer(void){

	_driver_rs485 = new SerialPckt(PA_2, PA_3, 115200, PA_1);
	_base_rs485 = new ProtocolBase(_driver_rs485, ITF_RS485);	// Instance obecne vrstvy protokolu nad danou HW instanci.
	_base_rs485->set_my_short_id(SHORT_ID_DEV_DEF);

	_plus_rs485 = new ProtocolPlus(_base_rs485);
	_plus_rs485->attach_public_plus_user_callback_rx_finished(&user_rx_finished);
	_plus_rs485->attach_public_plus_user_callback_tx_finished(&user_tx_finished);
	_plus_rs485->attach_public_plus_user_callback_tx_failed(&user_tx_failed);
	_plus_rs485->attach_public_plus_enum_callback_connection_change(&enum_connection_change);

	Thread::wait(100);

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





int main(int argc, char* argv[]){
	BYZANCE_UNUSED_ARG(argv);
	BYZANCE_UNUSED_ARG(argc);

	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);


    pc.baud(115200);

    pc.printf("Welcome to DEVICE (%s).\n\n", __TIME__);
    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Firmware build ID is %s\n", TOSTRING(__BUILD_ID__));
    pc.printf("%s: %d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
    pc.printf("get_chip_hash = 0x%08X\n", get_chip_hash());

    pc.printf("TEST PLUS PRODUCER = DEVICE\n", get_chip_hash());

	main_thread_id = osThreadGetId();

    Byzance::init();
    Byzance::connect();

    button.rise(&ButtonFunCall);

    /*
     * producer thread
     */
	_thread_protocol = new Thread(osPriorityNormal, 8192);
	_thread_protocol->start(&producer);

	uint32_t k = 0;

    while(true){

    	// Cekej na jakoliv signal.
    	osEvent evt = Thread::signal_wait(0, 1);

        if (evt.value.signals & SGN_MAIN_BTN)  {

        	/*
			 * stisknul jsem tlačítko -> vyšle se transakce
			 */
        	pc.printf((const char*)">>> Sending data start\n\r");

			uint32_t pom = _plus_rs485->lock((uint32_t) osWaitForever);
			if(pom != 0){
				pc.printf("Send lock err=%d\n\n", pom);
				continue;
			}

			CreateDummyData(pole, 250);				// Vygenerovani dat.
			int16_t ret = _plus_rs485->send_user(pole, 26*4, SHORT_ID_YODA);
			pc.printf("_plus vratil =%d\n\n", ret);

			_plus_rs485->unlock();

        	pc.printf((const char*)">>> Sending data end\r");

        }

        if(k%500==0){
        	pc.printf("my_id = %d\n", _base_rs485->get_my_short_id());
        }

        k++;

    }
}



