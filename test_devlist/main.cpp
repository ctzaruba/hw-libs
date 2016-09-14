#include "mbed.h"

#include "byzance.h"

#include "DevList.h"
#include "ExtMem.h"
#include "extmem_config.h"

DigitalOut	ledRed(LED_RED);
DigitalOut	ledGrn(LED_GREEN);
DigitalOut	ledSys(LED_SYS);
InterruptIn button(USER_BUTTON);

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

DevList *_devlist;
ExtMem *_extmem;

int main(int argc, char* argv[])
{

	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_DEBUG);

    pc.baud(115200);

    BYZANCE_UNUSED_ARG(argc);
    BYZANCE_UNUSED_ARG(argv);

	external_spiflash spi_settings;

	spi_settings.speed	 		= 21000000;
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

	_extmem->init(&spi_settings);

	pc.printf("DevList test\n");

	_devlist = new DevList(_extmem);

	char temp_fullid[25];
	int16_t short_id;

	// because random is not so random
	// generate some seed
	srand(time(NULL));

	for(uint32_t i = 0; i<10; i++){
		// vygeneruje random fullid
		sprintf(temp_fullid, "%08X%08X%08X", rand(), rand(), rand());

		// prida do device
		short_id = _devlist->add_device(temp_fullid, 1, (ItfEnum_TypeDef)i);
		if(short_id<0){
			pc.printf("Add device %s error\n", temp_fullid);
		} else {
			pc.printf("New device %s short_id = %d\n", temp_fullid, short_id);
		}
	}

  while(true) {
    ledSys = !ledSys;
    wait_ms(200);    
  }
}
