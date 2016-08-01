#include "mbed.h"
#include "byzance.h"
#include "ExtMem.h"
#include "extmem_config.h"
 
Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

DigitalOut ledRed(LED_RED);
DigitalOut ledGrn(LED_GRN);
DigitalOut ledSys(LED_SYS);

ExtMem *extmem;

int main() {

	pc.baud(115200);
	pc.printf("Hello world from FlashFlag\n");

	uint32_t flashFlag	= 0;
	uint32_t firmwSize	= 0;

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
	spi_settings.spi_mosi		= PC_3;
	spi_settings.spi_miso		= PC_2;
	spi_settings.spi_sck		= PB_10;
	spi_settings.spi_csn		= PD_7;

	extmem->init(&spi_settings);

	flashFlag = 1;
	firmwSize = 123456;

	extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_FLASHFLAG, &flashFlag, EXTMEM_SIZEOF_FLASHFLAG);
	pc.printf("Writing flashflag (flashFlag = 0x%08X)!\n", flashFlag);
	extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_FIRMWARE_SIZE, &firmwSize, EXTMEM_SIZEOF_YODA_FIRMWARE_SIZE);
	pc.printf("Writing firmwSize (firmwSize = 0x%08X)!\n", firmwSize);

	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_FLASHFLAG, &flashFlag, EXTMEM_SIZEOF_FLASHFLAG);
	pc.printf("Reading flashflag (flashFlag = 0x%08X)!\n", flashFlag);
	extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_FIRMWARE_SIZE, &firmwSize, EXTMEM_SIZEOF_YODA_FIRMWARE_SIZE);
	pc.printf("Reading firmwSize (firmwSize = 0x%08X)!\n", firmwSize);

	pc.printf("Done. \n");

	while(1){

        ledSys = 1;
		wait_ms(200);
		ledSys = 0;
        wait_ms(200);
	}

}
