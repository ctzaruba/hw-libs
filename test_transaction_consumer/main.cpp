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

#define LISTENING_ID	0xAA

uint32_t crc_passed = 0;
uint32_t crc_failed = 0;

/*
 * vrátí 1, pokud CRC transakce sedí
 */
bool verify_crc(uint8_t *data, uint16_t len){

	// první 4 byty budou CRC
	uint32_t crc_calculated = 0;

	for(uint16_t i = 4; i<len; i++){
		crc_calculated+=data[i];
	}

	// zkopíruje si první 4 znaky, což by mělo být CRC
	uint32_t crc_received;
	memcpy(&crc_received, data, 4);

	pc.printf("crc rec:0x%08X, calc:0x%08X\n", crc_received, crc_calculated);

	if(crc_calculated==crc_received){
		return 1;
	}

	return 0;
}

void vyzvedavac(Transaction_RX_t * transaction){
	transaction->picked_up = PICKED_UP_STATES_DATA_PICKED;
	pc.printf("main: rx TID=%d, len=%d\n", transaction->tid, transaction->len);
	//pc.printf("data: %s\n", transaction->data+4);
	k++;
	if(verify_crc(transaction->data, transaction->len)){
		pc.printf("main: CRC OK\n");
		crc_passed++;
	} else {
		pc.printf("main: CRC ERROR\n");
		crc_failed++;
	}
	pc.printf("main: CRC passed = %d, CRC failed = %d\n", crc_passed, crc_failed);
}

void consumer(void){

	_driver_rs485 = new SerialPckt(PA_2, PA_3, 115200, PA_1);
	_base_rs485 = new ProtocolBase(_driver_rs485, ITF_RS485);
	_base_rs485->set_my_short_id(LISTENING_ID);

	pc.printf("**************************************\n");
	pc.printf("***** LISTENING ADDRESS = 0x%02X *******\n", LISTENING_ID);
	pc.printf("**************************************\n");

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



