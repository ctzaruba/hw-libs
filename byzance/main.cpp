#include "mbed.h"


// nasledujici 2 radky jsou urceny pouze pro interni debug byzance knihovny
/*
#include "ByzanceLogger.h"
#define MQTT_DEBUG 1
*/

#include "byzance.h"
#include "Sender.h"


InterruptIn 						button(USER_BUTTON);
Serial 								pc(SERIAL_TX, SERIAL_RX); // tx, rx
char								txt[25];

osThreadId 							main_thread_id;




#define MEMORY_STATISTICS 			0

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



void ButtonExecute(){
	LedModule::set(LED_ID_RED, 1);
	wait_ms(250);

	uint8_t pom;
	bool pom2;


	if(button.read() == 1){
		pc.printf((const char*)"Button pressed - LONG.\n\r");
		//ByzanceCore::_sender->force_enum(SHORT_ID_BROADCAST);

	/*	uint32_t temp = ByzanceCore::_sender->_my_id.radio_address;
		ByzanceCore::_sender->_radio_man.addr_backup = RADIO_NRF_ADDRESS_SERVICE;
		Thread::wait(5);

		///ByzanceCore::_sender->_my_id.radio_address = RADIO_NRF_ADDRESS_SERVICE;
		ByzanceCore::_sender->send_beacon(2);
		Thread::wait(5);
		ByzanceCore::_sender->_my_id.radio_address = temp;*/
		/*
		ByzanceCore::_sender->_dev_man.power_up_time = ByzanceCore::_sender->_sender_timer.read_ms();
		ByzanceCore::_sender->_dev_man.state = DEV_MAN_POWER_UP;
		ByzanceCore::_sender->_radio_man.state = RADIO_MAN_NOTHING;*/


	}else{
		pc.printf((const char*)"Button pressed - SHORT.\n\r");
		/*bool pom = Byzance::_spi->is_locked() == BYZ_SPI_BUSY;
		pc.printf("ISR A: %s\n", pom ? "busy" : "free");
		if(pom){
			Byzance::_spi->unlock();
		}else{
			if(Byzance::_spi->take_lock() == BYZ_SPI_BUSY){
				pc.printf("ISR: nepovedlo se zamknout");
			}
		}
		pom = Byzance::_spi->is_locked() == BYZ_SPI_BUSY;
		pc.printf("ISR B: %s\n", pom ? "busy" : "free"); */

		pc.printf("radio_address=0x%08X\n", ByzanceCore::_sender->_my_id.radio_address);

		pc.printf("-------------\n");
		DevList::print();
		pc.printf("-------------\n");
	}


	/*pc.printf("__FUNCTION__ = %s\n", __FUNCTION__);
	pc.printf("__PRETTY_FUNCTION__ = %s\n", __PRETTY_FUNCTION__);*/

    pc.printf((const char*)"Button exit.\n\r");
    LedModule::set(LED_ID_RED, 0);
}



void ButtonFunCall(void){
	osSignalSet(main_thread_id, SGN_MAIN_BTN);	// Vola se s ID obsluhujiciho threadu a ciselm signalu.
}




int main(int argc, char* argv[]){
	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_LOG);
	ByzanceLogger::enable_prefix(false);

	main_thread_id = osThreadGetId();


    pc.baud(921600);

    BYZANCE_UNUSED_ARG(argc);
    BYZANCE_UNUSED_ARG(argv);

    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Firmware build ID is %s\n", TOSTRING(__BUILD_ID__));
    // verze společné knihovny ByzanceCore
    pc.printf("%10s: %d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_SUBMINOR);
    // verze specifické knihovny podle typu targetu
    pc.printf("%10s: %d.%d.%d;\n", (char*)BYZANCE_LIB_NAME, (unsigned int)BYZANCE_LIB_VERSION_MAJOR, (unsigned int)BYZANCE_LIB_VERSION_MINOR, (unsigned int)BYZANCE_LIB_VERSION_SUBMINOR);
    pc.printf("Waiting for init...\n");
    pc.printf("get_chip_hash = 0x%08X\n", get_chip_hash());



    Byzance::init();
    pc.printf("Waiting for connection...\n");

    // pokud se byzance knihovně nepodaří připojit k serveru (vrátí nenulové číslo),
    // tak se resetne procesor a zkusí to znovu
    Byzance::connect();

    Byzance::_wd->caused_reset(txt);
    pc.printf("Reset caused by: %s\n", txt);


	pc.printf("Connect passed\n");

    button.rise(&ButtonFunCall);
    //button.mode(PullUp);

#if THREAD_DEBUG
    pc.printf("THREADS:\n");
	pc.printf("main_thread_id =     %p\n", main_thread_id);
	//pc.printf("_thread_sender_id =  %p\n", (osThreadId)ByzanceCore::_sender->_thread_sender->gettid());
	pc.printf("_thread_sender_id =  %p\n", (osThreadId)ByzanceCore::_sender->get_my_id());
    pc.printf("Main thread acces test: %p, %p, ID=%p\n", main_thread_id, Thread::gettid(),  Sender::_thread_sender->gettid());
#endif


	uint64_t mac;
	uint8_t cntr = 0;
	get_mac_address(&mac);

	while(true) {
    	// Cekej na jakoliv signal.
    	osEvent evt = Thread::signal_wait(0, 500);

    	/*get_mac_address(&mac);
    	ByzanceCore::_sender->_plus_nrf->send_beacon((uint32_t) mac & 0xFFFFFFFF, cntr);
    	pc.printf("beacon cislo %d\n", cntr++);*/



        if (evt.value.signals & SGN_MAIN_BTN)  {
        	 pc.printf("[SIGNAL] SGN_MAIN_BTN\n");
        	 ButtonExecute();
        }

#if THREAD_DEBUG
        else if (evt.value.signals & SGN_MAIN_SENDER)  {
        	pc.printf("[SIGNAL] SGN_MAIN_SENDER\n");
        }
        //pc.printf("neco..\n");
        //pc.printf("%s\n", Byzance::_spi->is_locked() == BYZ_SPI_BUSY ? "busy" : "free");
#endif


#if MEMORY_STATISTICS
		pc.printf("********************************************\n");
		pc.printf("stack size = %d\n", Byzance::_mqttThread->stack_size());
		pc.printf("free stack = %d\n", Byzance::_mqttThread->free_stack());
		pc.printf("used stack = %d\n", Byzance::_mqttThread->used_stack());
		pc.printf("max stack = %d\n", Byzance::_mqttThread->max_stack());
		pc.printf("********************************************\n");
#endif
    }
}
