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
#include "ProtocolPlus.h"
#include "Sender.h"


InterruptIn 						button(USER_BUTTON);
Serial 								pc(SERIAL_TX, SERIAL_RX); // tx, rx
char								txt[25];

osThreadId 							main_thread_id;

/*
ProtocolDriverBase			* _driver_rs485;
ProtocolBase				* _base_rs485;
DeviceStateStructTypeDef	* _my_id;

ProtocolPlus				* _plus_rs485;
Thread						*_thread_protocol;*/
//Sender						* _sender;
uint32_t k = 0;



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
	message_struct msg;
	LedModule::set(LED_ID_RED, 1);
	wait_ms(250);

	if(button.read() == 1){
		pc.printf((const char*)"Button pressed - LONG.\n\r");

		/*pc.printf((const char*)"Test volneho heapu\n\r");
		for (int var = 0; var < 10000; var++) {
			char * pom = (char *) malloc(16 * sizeof(char));
			if(pom == NULL){
				pc.printf("alokoval jsem %d Byte\n", 16*var); 	break;
			}
		}*/

		//pc.printf((const char*)"Ping return=%d\n", _plus_rs485->send_ping(0x12345678, 3));
		//pc.printf((const char*)"Beacon return=%d\n", _plus_rs485->send_beacon(0x11447700, 12));
		//pc.printf((const char*)"Send bin return=%d\n", _plus_rs485->send_bin(15000, 0, BIN_TYPE_FW));

		//msg.topic.assign("yoda_003E00523533510B34353732/device_in/001C00084247430D20363439/datetime");
		msg.topic.assign("001C00084247430D20363439/datetime");
		msg.payload.assign("Obsah topicu");
		pc.printf((const char*)"topic=%s\n", msg.topic.c_str());
		pc.printf((const char*)"payload=%s\n", msg.payload.c_str());
		//_sender->send_msg(&msg);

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


void vyzvedavac(Transaction_RX_t * data){
	data->picked_up = PICKED_UP_STATES_DATA_PICKED;
	pc.printf("[%d] TID=%d\n", k, data->tid);
	k++;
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
void enum_new_device_found(const char * full_id){
	pc.printf("ENUM New device found: %s\n", full_id);
}




/*void protocol_thread_run(void){
    // ############################################################
    // ## Testovani low vrstvy protokolu - inicializace
    // ############################################################
    _driver_rs485 = new SerialPckt(Y05, Y04, 115200, Y03);		// Vytvoreni HW instance s odesli/prijmi pckt
	_base_rs485 = new ProtocolBase(_driver_rs485, ITF_RS485);	// Instance obecne vrstvy protokolu nad danou HW instanci.
	_base_rs485->set_my_short_id(SHORT_ID_YODA);
	pc.printf(":_base_rs485 inited.\n");

	_base_rs485->attach_base_callback_rx_finished(&vyzvedavac);


	// ############################################################
	// ## Testovani PLUS vrstvy
	// ############################################################
	 _plus_rs485 = new ProtocolPlus(_base_rs485);
	 _plus_rs485->attach_public_plus_user_callback_rx_finished(&user_rx_finished);
	 _plus_rs485->attach_public_plus_user_callback_tx_finished(&user_tx_finished);
	 _plus_rs485->attach_public_plus_user_callback_tx_failed(&user_tx_failed);
	 _plus_rs485->attach_public_plus_enum_callback_new_device_found(&enum_new_device_found);


	pc.printf("Spoustim protocol thread..\n");
	while(true){
		_plus_rs485->state_machine();
		Thread::wait(1);
	}
}*/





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
    Byzance::connect();
    button.rise(&ButtonFunCall);

    int16_t neco;
    DevList::add_device(&neco, "001C00084247430D20363439", true);
   /* _sender = new Sender(NULL, NULL);
    _sender->init();*/

	Thread::wait(500);

	//_thread_protocol = new Thread(osPriorityNormal, 8192);
	//_thread_protocol->start(&protocol_thread_run);

	while(true) {
    	// Cekej na jakoliv signal.
    	osEvent evt = Thread::signal_wait(0,1);

        if (evt.value.signals & SGN_MAIN_BTN)  {
        	 pc.printf("[SIGNAL] SGN_MAIN_BTN\n");
        	 ButtonExecute();
        }
    }
}






