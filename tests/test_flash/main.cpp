#include "byzance.h"

Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

#define TEST_DATA_SIZE 64

void init(){

	pc.baud(115200);

	pc.printf("**************************\n");
	pc.printf("* FLASH TEST\n");
	pc.printf("**************************\n");

	while(!Flash::ready()){
		pc.printf("flash not ready\n");
		ThisThread::sleep_for(10);
	}

	pc.printf("flash ready\n");

	pc.printf("flash size = %d\n", Flash::size());

	char test_write[TEST_DATA_SIZE];

	// create dummy data
	for(uint32_t i=0; i<TEST_DATA_SIZE; i++){
		test_write[i] = i;
	}

	int rc = 0;

	rc = Flash::write(0, test_write, sizeof(test_write));
	if(rc>0){
		pc.printf("sucessfully written %d bytes\n", rc);
	} else {
		pc.printf("error while write (err=%d)\n", rc);
		while(1){

		}
	}

	char test_read[TEST_DATA_SIZE];
	rc = Flash::read(0, test_read, sizeof(test_read));
	if(rc>0){
		pc.printf("sucessfully read %d bytes\n", rc);
	} else {
		pc.printf("error while read (err=%d)\n", rc);
		while(1){

		}
	}

	uint32_t diff = 0;

	for(uint32_t i = 0; i<TEST_DATA_SIZE; i++){
		if(test_read[i]!=test_write[i]) diff++;
	}

	if(diff){
		pc.printf("error in %d bytes\n", diff);
	} else {
		pc.printf("%d bytes written and read successfully\n", TEST_DATA_SIZE);
	}

}

void loop(){
	ThisThread::sleep_for(500);
}



