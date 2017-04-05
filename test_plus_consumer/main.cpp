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


InterruptIn 		button(USER_BUTTON);
Serial 				pc(SERIAL_TX, SERIAL_RX); // tx, rx
char				txt[25];

osThreadId 			main_thread_id;


ProtocolDriverBase	* _driver_rs485;
ProtocolBase		* _base_rs485;

ProtocolPlus		* _plus_rs485;

Thread				*_thread_protocol;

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




void consumer(void){

    _driver_rs485 = new SerialPckt(Y05, Y04, 115200, Y03);		// Vytvoreni HW instance s odesli/prijmi pckt
	_base_rs485 = new ProtocolBase(_driver_rs485, ITF_RS485);	// Instance obecne vrstvy protokolu nad danou HW instanci.
	_base_rs485->set_my_short_id(SHORT_ID_YODA);

	_base_rs485->attach_base_callback_rx_finished(&vyzvedavac);

	_plus_rs485 = new ProtocolPlus(_base_rs485);
	_plus_rs485->attach_public_plus_user_callback_rx_finished(&user_rx_finished);
	_plus_rs485->attach_public_plus_user_callback_tx_finished(&user_tx_finished);
	_plus_rs485->attach_public_plus_user_callback_tx_failed(&user_tx_failed);
	_plus_rs485->attach_public_plus_enum_callback_new_device_found(&enum_new_device_found);

	while(true){
		_plus_rs485->state_machine();
		Thread::wait(1);
	}
}


int main(int argc, char* argv[]){
    BYZANCE_UNUSED_ARG(argc);
    BYZANCE_UNUSED_ARG(argv);

	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_LOG);
	ByzanceLogger::enable_prefix(false);

    pc.baud(115200);

    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Build ID = %s\n", TOSTRING(__BUILD_ID__));
    pc.printf("Version = %s%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
    pc.printf("Waiting for init...\n");
    pc.printf("get_chip_hash = 0x%08X\n", get_chip_hash());

    pc.printf("TEST PLUS CONSUMER = YODA\n", get_chip_hash());

	main_thread_id = osThreadGetId();


    Byzance::init();
    Byzance::connect();

    button.rise(&ButtonFunCall);

	_thread_protocol = new Thread(osPriorityNormal, 8192);
	_thread_protocol->start(&consumer);

	while(true) {

		Thread::wait(500);

    }
}
