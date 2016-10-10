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

ExtMem *_extmem;

int main(int argc, char* argv[])
{

	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_INFO);

    pc.baud(115200);

    BYZANCE_UNUSED_ARG(argc);
    BYZANCE_UNUSED_ARG(argv);

	external_spiflash spi_settings;

	spi_settings.speed	 		= 5250000;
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

	DevList::init(_extmem);

	wait_ms(200);
	DevList::clear_list();
	wait_ms(200);


	char temp_fullid[25];
	char *temp_fullid_ptr;

	temp_fullid_ptr = temp_fullid;

	int16_t short_id;
	signed char rc = 0;

	pc.printf("-------------\n");
	pc.printf("DevList po nacteni\n");
	pc.printf("delka RAM = %d, delka FLASH = %d\n", DevList::list_length(), DevList::list_length_flash());
	for(uint8_t i = 0; i < DevList::list_length(); i++){
		temp_fullid_ptr = DevList::get_full_id_at_index(i);
		pc.printf("Index = %03d, short id=0x%04X: %s, saved=%d, state=%d, itf=%d, timeout=%d\n", i, DevList::get_short_id(temp_fullid_ptr), temp_fullid_ptr, DevList::is_saved(temp_fullid_ptr), DevList::get_state(temp_fullid_ptr), DevList::get_itf(temp_fullid_ptr), DevList::get_timeout_cnt(temp_fullid_ptr));
	}
	pc.printf("-------------\n");

	// because random is not so random
	// generate some seed
	srand(time(NULL));

	pc.printf("Pridavame nasledujici zarizeni do flashky: \n");

	for(uint32_t i = 0; i < 4; i++){
		// vygeneruje random fullid
		sprintf(temp_fullid, "%08X%08X%08X", rand(), rand(), rand());

		// prida do device
		short_id = DevList::add_device(temp_fullid, 1);
		if(short_id<0){
			pc.printf("Add device %s error\n", temp_fullid);
		} else {
			pc.printf("%03d = %s\n", short_id, temp_fullid);
		}
	}

	pc.printf("-------------\n");
	pc.printf("Znovu vypis celeho listu\n");
	pc.printf("delka RAM = %d, delka FLASH = %d\n", DevList::list_length(), DevList::list_length_flash());
	for(uint8_t i = 0; i < DevList::list_length(); i++){
		temp_fullid_ptr = DevList::get_full_id_at_index(i);
		pc.printf("Index = %03d, short id=0x%04X: %s, saved=%d, state=%d, itf=%d, timeout=%d\n", i, DevList::get_short_id(temp_fullid_ptr), temp_fullid_ptr, DevList::is_saved(temp_fullid_ptr), DevList::get_state(temp_fullid_ptr), DevList::get_itf(temp_fullid_ptr), DevList::get_timeout_cnt(temp_fullid_ptr));
	}
	pc.printf("Part 1 end\n-------------\n");

	temp_fullid_ptr = DevList::get_full_id(0);
	pc.printf("Full ID zarizeni na nultem indexu je: %s\n", temp_fullid_ptr);
	DevList::remove_device(temp_fullid_ptr);
	pc.printf("Nyni se melo odebrat.\n");



	pc.printf("-------------\n");

	pc.printf("Znovu vypis celeho listu\n");
	pc.printf("delka RAM = %d, delka FLASH = %d\n", DevList::list_length(), DevList::list_length_flash());

	for(uint8_t i = 0; i < DevList::list_length(); i++){
		temp_fullid_ptr = DevList::get_full_id_at_index(i);
		pc.printf("Index = %03d, short id=0x%04X: %s, saved=%d, state=%d, itf=%d, timeout=%d\n", i, DevList::get_short_id(temp_fullid_ptr), temp_fullid_ptr, DevList::is_saved(temp_fullid_ptr), DevList::get_state(temp_fullid_ptr), DevList::get_itf(temp_fullid_ptr), DevList::get_timeout_cnt(temp_fullid_ptr));
	}

	pc.printf("Part 2 end\n-------------\n");





	pc.printf("Nyni se cely devlist smaze rucne od zacatku. \n");
	pc.printf("Trva to, protoze se zarizeni musi preindexovavat\n");
	wait_ms(200);


	uint32_t cnt = 0;

	while(DevList::list_length()){
		rc = DevList::remove_device(DevList::get_full_id_at_index(0));
		if(rc){
			pc.printf("Chyba mazani (kod= %d)\n", rc);
		} else {
			pc.printf("Smazano %d zarizeni\n", cnt);
		}
		cnt++;
	}

	pc.printf("Po smazani:\n");
	pc.printf("delka RAM = %d, delka FLASH = %d\n", DevList::list_length(), DevList::list_length_flash());

	pc.printf("Part 3 end\n-------------\n");



	pc.printf("Zase si naplnim list do RAMky bez interfacu: \n");

	for(uint32_t i = 0; i < 7; i++){
		// vygeneruje random fullid
		sprintf(temp_fullid, "%08X%08X%08X", rand(), rand(), rand());

		// prida do device
		short_id = DevList::add_device(temp_fullid, 0);
		if(short_id < 0){
			pc.printf("Add device %s error\n", temp_fullid);
		} else {
			pc.printf("short_id = 0x%04X: %s\n", short_id, temp_fullid);
		}
	}
	pc.printf("Part 4 end\n-------------\n");




	pc.printf("Znovu vypis celeho listu:\n");
	pc.printf("delka RAM = %d, delka FLASH = %d\n", DevList::list_length(), DevList::list_length_flash());

	for(uint8_t i = 0; i < DevList::list_length(); i++){
		temp_fullid_ptr = DevList::get_full_id_at_index(i);
		pc.printf("%03d = %s, saved=%d, state=%d, itf=%d, timeout=%d\n", i, temp_fullid_ptr, DevList::is_saved(temp_fullid_ptr), DevList::get_state(temp_fullid_ptr), DevList::get_itf(temp_fullid_ptr), DevList::get_timeout_cnt(temp_fullid_ptr));
	}
	pc.printf("Part 5 end\n-------------\n");



	pc.printf("Smazu prvni a posledni prvek\n");
	pc.printf("prvni    = %s\n", DevList::get_full_id_at_index(0));
	rc = DevList::remove_device(DevList::get_full_id_at_index(0));
	if(rc){
		pc.printf("Chyba mazani (kod= %d)\n", rc);
	}
	pc.printf("posledni = %s\n", DevList::get_full_id_at_index(DevList::list_length()-1));
	rc = DevList::remove_device(DevList::get_full_id_at_index(DevList::list_length()-1));
	if(rc){
		pc.printf("Chyba mazani (kod= %d)\n", rc);
	}

	pc.printf("Prvni a posledni smazan.\n");
	pc.printf("Part 6 end\n-------------\n");




	pc.printf("Znovu vypis celeho listu\n");
	pc.printf("delka RAM = %d, delka FLASH = %d\n", DevList::list_length(), DevList::list_length_flash());

	for(uint8_t i = 0; i < DevList::list_length(); i++){
		temp_fullid_ptr = DevList::get_full_id_at_index(i);
		pc.printf("Index = %03d, short id=0x%04X: = %s, saved=%d, state=%d, itf=%d, timeout=%d\n", i, DevList::get_short_id(temp_fullid_ptr), temp_fullid_ptr, DevList::is_saved(temp_fullid_ptr), DevList::get_state(temp_fullid_ptr), DevList::get_itf(temp_fullid_ptr), DevList::get_timeout_cnt(temp_fullid_ptr));
	}
	pc.printf("Part 7 end\n-------------\n");



	pc.printf("Cely list si vemu a ulozim do sebe samotneho, ale tentokrat s parametrem state na nejakou hodnotu\n");
	for(uint32_t i = 0; i < DevList::list_length(); i++){
		temp_fullid_ptr = DevList::get_full_id_at_index(i);
		pc.printf("pracuju s indexem %d, tj short id=0x%04X a Full ID %s\n", i, DevList::get_short_id(temp_fullid_ptr), temp_fullid_ptr);
		DevList::add_device(temp_fullid_ptr, 0);
		DevList::set_state(temp_fullid_ptr, (StateEnum_TypeDef)i);
	}

	pc.printf("-------------\n");

	pc.printf("Znovu vypis celeho listu\n");
	pc.printf("delka RAM = %d, delka FLASH = %d\n", DevList::list_length(), DevList::list_length_flash());

	for(uint8_t i = 0; i < DevList::list_length(); i++){
		temp_fullid_ptr = DevList::get_full_id_at_index(i);
		pc.printf("%03d = %s, saved=%d, state=%d, itf=%d, timeout=%d\n", i, temp_fullid_ptr, DevList::is_saved(temp_fullid_ptr), DevList::get_state(temp_fullid_ptr), DevList::get_itf(temp_fullid_ptr), DevList::get_timeout_cnt(temp_fullid_ptr));
	}

	pc.printf("-------------\n");

	pc.printf("Cely list si vemu a ulozim do sebe samotneho, ale tentokrat s parametrem save a interface.\n");
	pc.printf("Polozky listu by si mely zachovat state nastaveny v predchozim kroku.\n");
	for(uint32_t i = 0; i < DevList::list_length(); i++){
		temp_fullid_ptr = DevList::get_full_id_at_index(i);
		pc.printf("pracuju s %d zarizenim %s\n", i, temp_fullid_ptr);
		DevList::add_device(temp_fullid_ptr, 1);
		DevList::set_itf(temp_fullid_ptr, (ItfEnum_TypeDef)i);
	}

	pc.printf("-------------\n");

	pc.printf("Znovu vypis celeho listu\n");
	pc.printf("delka RAM = %d, delka FLASH = %d\n", DevList::list_length(), DevList::list_length_flash());

	for(uint8_t i = 0; i < DevList::list_length(); i++){
		temp_fullid_ptr = DevList::get_full_id_at_index(i);
		pc.printf("%03d = %s, saved=%d, state=%d, itf=%d, timeout=%d\n", i, temp_fullid_ptr, DevList::is_saved(temp_fullid_ptr), DevList::get_state(temp_fullid_ptr), DevList::get_itf(temp_fullid_ptr), DevList::get_timeout_cnt(temp_fullid_ptr));
	}

	pc.printf("-------------\n");

	pc.printf("Test done.\n");

	while(true) {
		ledSys = !ledSys;
		wait_ms(200);
	}
}
