#include "byzance.h"
//#include "Serial.h"
//#include "byzance_faults.h"
#include "SerialPckt.h"
#include "ProtocolDriverBase.h"
#include "ProtocolBase.h"

Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

DigitalOut	ledSys(LED_SYS);

ProtocolDriverBase			* _driver_rs485;
ProtocolBase				* _base_rs485;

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

void vyzvedavac(Transaction_RX_t * data){
	data->picked_up = PICKED_UP_STATES_DATA_PICKED;
	pc.printf("[%d] TID=%d\n", k, data->tid);
	k++;
}

void consumer(void){

	_driver_rs485 = new SerialPckt(PA_2, PA_3, 115200, PA_1);
	_base_rs485 = new ProtocolBase(_driver_rs485, ITF_RS485);
	_base_rs485->set_my_short_id(0xAA);

	_base_rs485->attach_base_callback_rx_finished(&vyzvedavac);

	while(true){
		 // TODO nezapomenout volat state machine
		_base_rs485->state_machine();	// TODO nezapomenout volat state machine
		// TODO nezapomenout volat state machine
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

	wait_ms(2000);

	pc.printf("Welcome to DEVICE (%s).\n\n", __TIME__);
	pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	pc.printf("Firmware build ID is %s\n", TOSTRING(__BUILD_ID__));
	pc.printf("%c%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
	pc.printf("get_chip_hash = 0x%08X\n", get_chip_hash());

	Thread thread(osPriorityNormal, 6144);
	thread.start(&consumer);

	pc.printf("\nwelcome to test_transaction_consumer = DEVICEG2\n");

	while(true){

		ledSys =! ledSys;
		Thread::wait(500);
    }
}



