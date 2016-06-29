#include "mbed.h"
#include "byzance.h"
#include "extmem.h"
 
Serial pc(SERIAL_TX, SERIAL_RX);

DigitalOut myled(LED1);

uint32_t i 			= 0;
uint32_t j 			= 0;
uint32_t size		= 0;
uint32_t bytes_ok	= 0;
uint32_t bytes_err	= 0;

#define DATA_SIZE		10000
#define DATA_ITERATION	20
#define DATA_OFFSET		1234
#define DATA_AUTOERASE	false // default

char readBuffer[DATA_SIZE];
char writeBuffer[DATA_SIZE];

int main() {

	external_spiflash spi_settings;

	spi_settings.speed	 		= 84000000;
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
	//PC_3, PC_2, PB_10, PD_7
	spi_settings.spi_mosi		= PC_3;
	spi_settings.spi_miso		= PC_2;
	spi_settings.spi_sck		= PB_10;
	spi_settings.spi_csn		= PD_7;

	ExtMem extmem(spi_settings);

	pc.baud(115200);

	pc.printf("Extmem test!\n");

	size = DATA_SIZE*DATA_ITERATION;

	if(DATA_AUTOERASE){
		pc.printf("Auto erase is ON!\n");
	} else {
		pc.printf("Auto erase is OFF!\n");

		uint32_t subsectorBegin = 0;
		subsectorBegin = extmem.calculate_subsector_index(PART_EXTFIRMWARE);
		uint32_t subsectorCnt = extmem.calculate_subsector_index(PART_EXTFIRMWARE+size) - extmem.calculate_subsector_index(PART_EXTFIRMWARE) + 1;

		pc.printf("Erasing %d sectors from sector with number %d\n", subsectorCnt, subsectorBegin);
		pc.printf("Erasing %d bytes from address 0x%08X\n", subsectorCnt*4096, subsectorBegin*4096);

		extmem.erase_subsectors(subsectorBegin, subsectorCnt);

	}

	// generate data
	for(i=0; i<DATA_SIZE; i++){
		writeBuffer[i] = i;
	}

	// write data
	for(i=0; i<DATA_ITERATION; i++){
		pc.printf("Pass %04d/%04d: Writing %d bytes of data!\n", i, DATA_ITERATION, DATA_SIZE);
		extmem.write_data(PART_EXTFIRMWARE, DATA_OFFSET + i*DATA_SIZE, writeBuffer, DATA_SIZE, DATA_AUTOERASE);
	}

	// read data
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

	pc.printf("%d expected to read\n", size);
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
