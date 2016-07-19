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
#define DATA_SIZE		10000
#define DATA_ITERATION	20
#define DATA_OFFSET		1234
#define DATA_AUTOERASE	false // default

char readBuffer[DATA_SIZE];
char writeBuffer[DATA_SIZE];

int main() {

	pc.baud(115200);

	pc.printf("Intmem test!\n");
	pc.printf("There are differences in Cortex M0 and M4 architecture for internal FLASH memory!\n");
	pc.printf("Try to compile and this example for multiple targets\n");

	char res = 0;

	char writebuffer[20];
	char readbuffer[20];

	for(i=0; i<20; i++){
		writebuffer[i] = 0xFF;
	}

	res = IntMem::write_config_data(INTPART_CONFIG, 0, writebuffer, sizeof(writebuffer));
	if(res){
		pc.printf("Chyba zapisu\n");
	}

	res = IntMem::read(INTPART_CONFIG, 0, readbuffer, sizeof(readbuffer));

	for(i=0; i<20; i++){
		pc.printf("read[%02d]=%d\n", i, readbuffer[i]);
	}

	while(1){

        ledSys = 1;
		wait_ms(200);
        ledSys = 0;
        wait_ms(200);
	}

}
