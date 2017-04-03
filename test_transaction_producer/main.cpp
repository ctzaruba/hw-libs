#include "byzance.h"
#include "SerialPckt.h"
#include "ProtocolDriverBase.h"
#include "ProtocolBase.h"

Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
DigitalOut	ledSys(LED_SYS);

ProtocolDriverBase			* _driver_rs485;
ProtocolBase				* _base_rs485;

uint32_t k = 0;

#define LISTENING_ID	0xEE

uint8_t	pole[500];

/* Vygeneruje testovaci data
 * @param pucData
 * @param ucLength - pocet dat v bytech
 */
void CreateDummyData(uint8_t* pucData, uint16_t uiLen, uint16_t seed) {
	for (uint16_t j = 0; j < uiLen; j++) {
		pucData[j] = (uint8_t) ('A') + (j+seed) % 26;
	}
}

uint32_t add_crc(uint8_t *data, uint16_t len){

	// první 4 byty budou CRC
	uint32_t crc = 0;

	for(uint16_t i = 4; i<len; i++){
		crc+=data[i];
	}

	// do čtř prvních bytů se CRC zkopíruje
	memcpy(data, &crc, 4);
}

void producer(void){

    _driver_rs485	= new SerialPckt(Y05, Y04, 115200, Y03);
	_base_rs485		= new ProtocolBase(_driver_rs485, ITF_RS485);
	_base_rs485->set_my_short_id(LISTENING_ID);

	pc.printf("**************************************\n");
	pc.printf("***** LISTENING ADDRESS = 0x%02X *******\n", LISTENING_ID);
	pc.printf("**************************************\n");

	srand(time(NULL));
	uint16_t data_len;

    uint32_t i = 0, k = 0;

    uint32_t crc_calculated = 0;

	while(true){

        if((i % 50) == 0){

        	if(k < 50){

        		// cekam, nez bude writeable


        		while(!_base_rs485->writeable()){
        			 //pc.printf("main: base not writeable\n");
        			 Thread::wait(1);
        			 _base_rs485->state_machine();
        		}

        		// vygeneruje data o náhodné, max. s povolenou délkou
        		data_len = rand()%BASE_TRANSACTION_MAX_DATA_LEN;

        		// první 4 byty budou kontrolní CRC celé transakce
        		// naplní v pole nějakým bordelem
        		CreateDummyData(pole, data_len, data_len);

        		// první 4 znaky nahradí CRCčkem dat od 4. znaku
        		crc_calculated = add_crc(pole, data_len);

        		int16_t ret = _base_rs485->send_data(pole, data_len, 0xAA, true, k);
        		 if(ret < 0){	// Test low lvl vrstvy protokolu
        			 pc.printf("main: base send data failed, k=%d, ret=%d, len=%d, crc=0x%08X\n", k, ret, data_len, crc_calculated);
        		 } else {
        			 pc.printf("main: base send data OK, k==%d, ret=%d, len=%d\n", k, ret, data_len);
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


