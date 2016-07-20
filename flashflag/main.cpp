#include "mbed.h"
#include "byzance.h"
#include "extmem.h"
 
Serial pc(PC_6, PC_7); // tx, rx

DigitalOut myled(LED1);

uint32_t i 			= 0;
uint32_t flashFlag	= 0;
uint32_t firmwSize	= 0;

#define OFFSET_FLASHFLAG 0
#define OFFSET_FIRMWSIZE 4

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

	flashFlag = 1;
	firmwSize = 123456;

	extmem.write_data(EXTPART_CONFIG, OFFSET_FLASHFLAG, (char*)&flashFlag, sizeof(flashFlag));
	pc.printf("Writing flashflag (flashFlag = 0x%08X)!\n", flashFlag);
	extmem.write_data(EXTPART_CONFIG, OFFSET_FIRMWSIZE, (char*)&firmwSize, sizeof(firmwSize));
	pc.printf("Writing firmwSize (firmwSize = 0x%08X)!\n", firmwSize);

	extmem.read_data(EXTPART_CONFIG, OFFSET_FLASHFLAG, (char*)&flashFlag, sizeof(flashFlag));
	pc.printf("Reading flashflag (flashFlag = 0x%08X)!\n", flashFlag);
	extmem.write_data(EXTPART_CONFIG, OFFSET_FIRMWSIZE, (char*)&firmwSize, sizeof(firmwSize));
	pc.printf("Reading firmwSize (firmwSize = 0x%08X)!\n", firmwSize);

	pc.printf("Done. \n");

	while(1){

        myled = 1;
		wait_ms(200);
        myled = 0;
        wait_ms(200);
	}

}
