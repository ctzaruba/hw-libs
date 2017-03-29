#include "mbed.h"

// hack kvuli kompilacnimu skriptu
#if 0
#include "Byzance.h"
#endif

#include "SerialPckt.h"

DigitalOut ledSys(LED_SYS);

Serial				pc(SERIAL_TX, SERIAL_RX); // tx, rx

ProtocolDriverBase	* _driver_rs485;

int main(int argc, char* argv[]){

    BYZANCE_UNUSED_ARG(argc);
    BYZANCE_UNUSED_ARG(argv);

    pc.baud(115200);

    pc.printf("\nwelcome to test_basepckt_producer = YODA\n");

    _driver_rs485 = new SerialPckt(Y05, Y04, 115200, Y03);

	BasePcktUnionTypeDef packet;
    uint32_t i = 0;
    uint32_t k = 0;

	while(true) {

		if(k%500==0){
			ledSys = !ledSys;

			//pc.printf("sent packet %d, tid=%d\n", i, packet.pckt.bTransactionId);

		}
		k++;

		packet.pckt.bTransactionId = i;
		sprintf((char*)packet.pckt.data, "TEST %d\n", (int)i);
		_driver_rs485->send_pckt(packet.all, sizeof(packet), 0);

		i++;

		Thread::wait(1);

	}
}


