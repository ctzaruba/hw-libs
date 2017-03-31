#include "byzance.h"
#include "SerialPckt.h"
#include "ProtocolDriverBase.h"
#include "ProtocolBase.h"

Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
DigitalOut	ledSys(LED_SYS);

ProtocolDriverBase			* _driver_rs485;
ProtocolBase				* _base_rs485;

uint32_t k = 0;

uint8_t	pole[500];

/* Vygeneruje testovaci data
 * @param pucData
 * @param ucLength - pocet dat v bytech
 */
void CreateDummyData(uint8_t* pucData, uint16_t uiLen) {
	for (uint16_t j = 0; j < uiLen; j++) {
		pucData[j] = (uint8_t) ('A') + j % 26;
	}
}

void producer(void){

    _driver_rs485 = new SerialPckt(Y05, Y04, 115200, Y03);
	_base_rs485 = new ProtocolBase(_driver_rs485, ITF_RS485);
	_base_rs485->set_my_short_id(0xEE);

	CreateDummyData(pole, 128);

    uint32_t i = 0, k = 0;

	while(true){

        if((i % 50) == 0){

        	if(k < 50){

        		// cekam, nez bude writeable


        		while(!_base_rs485->writeable()){
        			 //pc.printf("main: base not writeable\n");
        			 Thread::wait(1);
        			 _base_rs485->state_machine();
        		}

        		pc.printf("main: base WRITEABLE\n");


        		// poslu data
        		// data, data_len, dest_short_id, need_ack, tx_id, timeout
        		int16_t ret = _base_rs485->send_data(pole, 128, 0xAA, true, k);
        		 if(ret < 0){	// Test low lvl vrstvy protokolu
        			 pc.printf("main: base send data failed, k=%d, ret=%d\n", k, ret);
        		 } else {
        			 pc.printf("main: base send data OK, k==%d, ret=%d\n", k, ret);
        		 }
        	 }
        	 k++;
        }
        i++;

		// TODO nezapomenout volat state machine
        _base_rs485->state_machine();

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
    pc.printf("Version = %c%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
    pc.printf("Waiting for init...\n");
    pc.printf("get_chip_hash = 0x%08X\n", get_chip_hash());

	Thread thread(osPriorityNormal, 4096);
	thread.start(&producer);

	pc.printf("\nwelcome to test_transaction_producer = YODA\n");

	while(true) {
        Thread::wait(500);
        ledSys = !ledSys;
    }
}


