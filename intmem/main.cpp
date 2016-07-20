#include "mbed.h"
#include "byzance.h"
#include "IntMem.h"
#include "intmem_config.h"
 
Serial pc(SERIAL_TX, SERIAL_RX);

DigitalOut ledSys(LED_SYS);

uint32_t i 			= 0;
uint32_t j 			= 0;
uint32_t size		= 0;
uint32_t bytes_ok	= 0;
uint32_t bytes_err	= 0;

// handle with care the data offset
// you can damage main program in MCU
#define DATA_SIZE		2048
#define DATA_ITERATION	20
#define DATA_OFFSET		0
#define DATA_AUTOERASE	false // default

char readBuffer[DATA_SIZE];
char writeBuffer[DATA_SIZE];

uint32_t chyba = 0;

int main() {

	pc.baud(115200);

	pc.printf("Intmem test!\n");
	pc.printf("There are differences in Cortex M0 and M4 architecture for internal FLASH memory!\n");
	pc.printf("Try to compile and this example for multiple targets\n");

	char res = 0;

	for(i=0; i<DATA_SIZE; i++){
		writeBuffer[i] = i+0xAA;
	}

	res = IntMem::write_config_data(INTPART_DEVICE_FIRMWARE, DATA_OFFSET, writeBuffer, DATA_SIZE);
	if(res){
		pc.printf("Chyba zapisu\n");
	}

	res = IntMem::read_data(INTPART_DEVICE_FIRMWARE, DATA_OFFSET, readBuffer, DATA_SIZE);

	for(i=0; i<DATA_SIZE; i++){
		if(writeBuffer[i]!=readBuffer[i]) chyba++;
	}

	pc.printf("Test done (%d chyb).\n", chyba);

	while(1){

        ledSys = 1;
		wait_ms(200);
        ledSys = 0;
        wait_ms(200);
	}

}
