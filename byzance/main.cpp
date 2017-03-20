#include "mbed.h"


// nasledujici 2 radky jsou urceny pouze pro interni debug byzance knihovny
/*
#include "ByzanceLogger.h"
#define MQTT_DEBUG 1
*/

#include "byzance.h"
#include "SerialPckt.h"
#include "ProtocolDriverBase.h"
#include "ProtocolBase.h"


InterruptIn 						button(USER_BUTTON);
Serial 								pc(SERIAL_TX, SERIAL_RX); // tx, rx
char								txt[25];

osThreadId 							main_thread_id;


ProtocolDriverBase			* _driver_rs485;
ProtocolBase				* _base_rs485;
DeviceStateStructTypeDef	* _my_id;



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

	if(button.read() == 1){
		pc.printf((const char*)"Button pressed - LONG.\n\r");

		pc.printf((const char*)"Test volneho heapu\n\r");
		for (int var = 0; var < 10000; var++) {
			char * pom = (char *) malloc(16 * sizeof(char));
			if(pom == NULL){
				pc.printf("alokoval jsem %d Byte\n", 16*var); 	break;
			}
		}
	}else{
		pc.printf((const char*)"Button pressed - SHORT.\n\r");
		pc.printf("-------------\n");
		DevList::print();
		pc.printf("-------------\n");
	}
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
    pc.printf("Build ID = %s\n", TOSTRING(__BUILD_ID__));
    pc.printf("Version = %s%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
    pc.printf("Waiting for init...\n");
    pc.printf("get_chip_hash = 0x%08X\n", get_chip_hash());

    Byzance::init();
    pc.printf("Waiting for connection...\n");

    // pokud se byzance knihovně nepodaří připojit k serveru (vrátí nenulové číslo),
    // tak se resetne procesor a zkusí to znovu
    Byzance::connect();

    Byzance::_wd->caused_reset(txt);
    pc.printf("Reset caused by: %s\n", txt);

    button.rise(&ButtonFunCall);
    //button.mode(PullUp);



    // ############################################################
    // ## Testovani low vrstvy protokolu - inicializace
    // ############################################################
    _driver_rs485 = new SerialPckt(Y05, Y04, 115200, Y03);	// Vytvoreni HW instance s odesli/prijmi pckt
	_base_rs485 = new ProtocolBase(_driver_rs485, ITF_RS485);	// Instance obecne vrstvy protokolu nad danou HW instanci.
	_my_id = new DeviceStateStructTypeDef();					// Vytvorim my_id strkturu zarizeni
	_my_id->my_short_id = 0xAA;									// Definice meho vlastniho Short ID


	_driver_rs485->attach_working_pckt_buff(_base_rs485->get_working_buff());	// DO HW casti dam odkaz na buffer pro ukladani pcktu.
	_base_rs485->attach_my_short_id(_my_id);					// Prihodim odkaz na my_id strkturu.

	Thread::wait(500);



	while(true) {
    	// Cekej na jakoliv signal.
    	osEvent evt = Thread::signal_wait(0, 5);

        // TODO nezapomenout volat state machine
        _base_rs485->state_machine();	// TODO nezapomenout volat state machine
        // TODO nezapomenout volat state machine


        if (evt.value.signals & SGN_MAIN_BTN)  {
        	 pc.printf("[SIGNAL] SGN_MAIN_BTN\n");
        	 ButtonExecute();
        }
    }
}




#ifdef ukazka_io
/*
 * Zaregistruju si analogové vstupy.
 * (to, co mi přijde z Blocka DO desky)
 * Budou vidět v Blocku.
 */
ANALOG_INPUT(blink_led, {
	pc.printf((const char*)"Analog.\n");
	LedModule::set(LED_ID_GREEN, (uint32_t) value);
	LedModule::set(LED_ID_RED, (uint32_t) value);
})


/*
 * Zaregist ruju si analogové vstupy.
 * (to, co mi přijde z Blocka DO desky)
 * Budou vidět v Blocku.
 */
DIGITAL_INPUT(blink_led2, {
	pc.printf((const char*)"Digital.\n");
	LedModule::set(LED_ID_GREEN, (uint32_t) value);
	LedModule::set(LED_ID_RED, (uint32_t) value);
})

/*
 * Zaregistruju si analogové vstupy.
 * (to, co mi přijde z Blocka DO desky)
 * Budou vidět v Blocku.
 */
MESSAGE_INPUT(blink_led3, {
	pc.printf((const char*)"Message.\n");

})
#endif


