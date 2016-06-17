#include "mbed.h"
#include "byzance.h"
#include "extmem.h"
 
Serial pc(PC_6, PC_7); // tx, rx

DigitalOut myled(LED1);

uint32_t i 			= 0;
uint32_t j 			= 0;
uint32_t bytes_total= 0;
uint32_t bytes_ok	= 0;
uint32_t bytes_err	= 0;

#define DATA_SIZE		10000
#define DATA_ITERATION	20
#define DATA_OFFSET		1234

char readBuffer[DATA_SIZE];
char writeBuffer[DATA_SIZE];

int main() {

	external_spiflash spi_settings;

	spi_settings.speed	 		= 64000000;
	spi_settings.manID	 		= 0x20;
	spi_settings.memType		= 0xBA;
	spi_settings.memCap 		= 0x17;
	spi_settings.size 			= SPIFLASH_SIZE;
	spi_settings.sectors 		= SPIFLASH_SECTORS;
	spi_settings.sector_size 	= SPIFLASH_SECTOR_SIZE;
	spi_settings.subsectors 	= SPIFLASH_SUBSECTORS;
	spi_settings.subsector_size = SPIFLASH_SUBSECTOR_SIZE;
	spi_settings.pages 			= SPIFLASH_PAGES;
	spi_settings.page_size 		= SPIFLASH_PAGE_SIZE;
	spi_settings.otp_bytes 		= SPIFLASH_OTP_BYTES;

	ExtMem extmem(spi_settings);

	pc.baud(115200);

	pc.printf("Extmem test!\n");

	for(i=0; i<DATA_SIZE; i++){
		writeBuffer[i] = i;
	}

	for(i=0; i<DATA_ITERATION; i++){
		pc.printf("Pass %04d/%04d: Writing %d bytes of data!\n", i, DATA_ITERATION, DATA_SIZE);
		extmem.write_data(PART_EXTFIRMWARE, DATA_OFFSET + i*DATA_SIZE, writeBuffer, DATA_SIZE);
		bytes_total+=DATA_SIZE;
	}

	for(i=0; i<DATA_ITERATION; i++){
		pc.printf("Pass %04d/%04d: Reading %d bytes of data!\n", i, DATA_ITERATION, DATA_SIZE);
		extmem.read_data(PART_EXTFIRMWARE, DATA_OFFSET + i*DATA_SIZE, readBuffer, DATA_SIZE);

		for(j=0; j<DATA_SIZE; j++){
			if(readBuffer[j] == j%256){
				bytes_ok++;
			} else {
				bytes_err++;
			}
		}
	}

	pc.printf("%d expected to read\n", bytes_total);
	pc.printf("%d bytes ok\n", bytes_ok);
	pc.printf("%d bytes error\n", bytes_err);

	pc.printf("---------------------------\n");

	while(1){

        myled = 1;
		wait_ms(200);
        myled = 0;
        wait_ms(200);
	}

}
