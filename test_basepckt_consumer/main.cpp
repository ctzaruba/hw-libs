#include "mbed.h"

// hack kvuli kompilacnimu skriptu
#if 0
#include "hack.h"
#endif

#include "SerialPckt.h"
#include <CircularBuffer.h>

DigitalOut ledSys(LED_SYS);

Serial	pc(SERIAL_TX, SERIAL_RX); // tx, rx

// je to pointer
ProtocolDriverBase		*_driver_rs485;

// je to instance
ProtocolBasePcktBuff	_borys_base_incomming_buff;

//DigitalOut testpin(X02);

bool data_ready = 0;

CircularBuffer<BasePcktUnionTypeDef, 32> cb;

BasePcktUnionTypeDef packet;

uint32_t counter_total = 0;
uint32_t counter_error = 0;
uint32_t last_second = 0;

void vyzvedavac(){
	_driver_rs485->rcvd_packet(packet.all, sizeof(packet));
	cb.push(packet);
	//pc.printf("rx:%d\n", packet.pckt.bTransactionId);
}

uint32_t cislo_chyby;

void chybovac(int cislo){
	cislo_chyby = cislo;
}

void stat(){
	pc.printf("PACKETS: total = %d, error = %d, last second = %d\n", counter_total, counter_error, last_second);
	last_second = 0;
}

int main(int argc, char* argv[]){
	BYZANCE_UNUSED_ARG(argv);
	BYZANCE_UNUSED_ARG(argc);

	pc.baud(115200);

	pc.printf("\nwelcome to test_basepckt_consumer = DEVICE\n");

	_driver_rs485 = new SerialPckt(PA_2, PA_3, 115200, PA_1);
	_driver_rs485->attach_data_ready(&vyzvedavac);
	_driver_rs485->attach_data_error(&chybovac);

	pc.printf("init OK\n");

	Ticker statistics;
	statistics.attach(&stat, 1.0);

	// při baud 115200 - 8.681 us na bit, 86us na byte (včetně start+stop)

	// reset - 5us, náhodně někdy až 40us
	// read_ms - asi 7 us
	// read_us - to samé
	// read(float) asi 10us

	bool rc;
	uint32_t k = 0;
	BasePcktUnionTypeDef lokal;
	uint32_t expected_packet=0;

	while(true) {

		if(k%500==0){
			ledSys = !ledSys;
		}

		if(cislo_chyby>100){
			pc.printf("cislo_chyby=%d\n", cislo_chyby);
			cislo_chyby = 0;
		}

		while(!cb.empty()){
			//testpin = 1;
			rc = cb.pop(lokal);

			// neco jsem vycetl
			if(rc) {

				//kontrola, kolik jsem ztratil packetu
				if(lokal.pckt.bTransactionId!=expected_packet){

					// uplne prvni packet se nepocita jako spatny, potrebuju zjistit jenom jeho cislo
					if(counter_total!=0){
						pc.printf("rcvd=%d, exp=%d, diff=%d\n", lokal.pckt.bTransactionId, expected_packet, lokal.pckt.bTransactionId-expected_packet);
						counter_error++;
					}
				}

				// vypocitam novy packet
				expected_packet = lokal.pckt.bTransactionId+1;
				if(expected_packet==4096) expected_packet = 0;

				// aktualizuju statistiky
				counter_total++;
				last_second++;


			}
			//testpin = 0;
		} // while

		k++;

    }
}



