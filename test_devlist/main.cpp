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


void ListPrint(void){
	char				*temp_ptr;
	int16_t 			temp_short_id;
	StateEnum_TypeDef	temp_state;
	ItfEnum_TypeDef		temp_itf;
	unsigned char 		temp_timeout_cnt;
	bool 				temp_saved;

	pc.printf("Print Device list:\n");
	pc.printf("delka RAM = %d, delka FLASH = %d\n", DevList::get_list_length(), DevList::get_list_length_flash());

	for(uint32_t i = 0; i < DevList::get_list_length(); i++){
		DevList::get_full_id_at_index(&temp_ptr, i);
		DevList::get_short_id(&temp_short_id, temp_ptr);
		DevList::get_state(&temp_state, temp_short_id);
		DevList::get_itf(&temp_itf, temp_short_id);
		DevList::get_timeout_cnt(&temp_timeout_cnt, temp_short_id);
		DevList::is_saved(&temp_saved, temp_short_id);

		pc.printf("Index = %03d, short id=0x%04X: %s, saved=%d, state=%d, itf=%d, timeout=%d\n", i, temp_short_id, temp_ptr, temp_saved, temp_state, temp_itf, temp_timeout_cnt);
	}

}

int main(int argc, char* argv[])
{

	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_INFO);

    pc.baud(921600);

    BYZANCE_UNUSED_ARG(argc);
    BYZANCE_UNUSED_ARG(argv);

    ByzanceSpi * _spi = new ByzanceSpi(Y17,  Y14, Y16);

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

	_extmem->init(&spi_settings, _spi);

	pc.printf("DevList test\n");

	DevList::init(_extmem);

	wait_ms(200);
	DevList::clear_list();
	wait_ms(200);


	char temp_full_id[25];
	char *temp_full_id_ptr;	//[25];

	int16_t short_id;
	signed char rc = 0;

	/*
	 * PART 0
	 */

	pc.printf("DevList po pocatecnim smazani\n");
	ListPrint(); // Vytisknu cely list
	pc.printf("Part 0 end\n-------------\n");

	/*
	 * PART 1
	 */

	// because random is not so random
	// generate some seed
	srand(time(NULL));

	pc.printf("Pridavame nasledujici zarizeni do flashky: \n");

	for(uint32_t i = 0; i < 4; i++){
		// vygeneruje random fullid
		sprintf(temp_full_id, "%08X%08X%08X", rand(), rand(), rand());

		// prida do device
		DevList::add_device(&short_id, temp_full_id, 1);
		if(short_id < 0){
			pc.printf("Add device %s error\n", temp_full_id);
		} else {
			pc.printf("%03d = %s\n", short_id, temp_full_id);
		}
	}

	pc.printf("-------------\n");
	ListPrint(); // Vytisknu cely list
	pc.printf("Part 1 end\n-------------\n");

	/*
	 * PART 2
	 */

	DevList::get_full_id_at_index(&temp_full_id_ptr, 0);
	pc.printf("Full ID zarizeni na nultem indexu je: %s\n", temp_full_id_ptr);
	DevList::remove_device(temp_full_id_ptr);
	pc.printf("Nyni se melo odebrat.\n");

	pc.printf("-------------\n");
	ListPrint(); // Vytisknu cely list
	pc.printf("Part 2 end\n-------------\n");

	/*
	 * PART 3
	 */

	pc.printf("Nyni se cely devlist smaze rucne od zacatku. \n");
	pc.printf("Trva to, protoze se zarizeni musi preindexovavat\n");
	wait_ms(200);
	uint32_t cnt = 0;
	DevList_TypeDef err;

	while(DevList::get_list_length()){
		DevList::get_full_id_at_index((char **) &temp_full_id_ptr, 0);
		if((err = DevList::remove_device(temp_full_id_ptr)) != DEVLIST_OK){
			pc.printf("Chyba mazani (kod= %d)\n", err);
		} else {
			pc.printf("Smazano %d zarizeni\n", cnt);
		}
		cnt++;
	}

	pc.printf("Po smazani:\n");
	ListPrint(); // Vytisknu cely list
	pc.printf("Part 3 end\n-------------\n");

	/*
	 * PART 4
	 */

	pc.printf("Zase si naplnim list do RAMky bez interfacu: \n");

	for(uint32_t i = 0; i < 7; i++){
		// vygeneruje random fullid
		sprintf(temp_full_id, "%08X%08X%08X", rand(), rand(), rand());

		// prida do device
		DevList::add_device(&short_id, temp_full_id, 0);
		if(short_id < 0){
			pc.printf("Add device %s error\n", temp_full_id);
		} else {
			pc.printf("short_id = 0x%04X: %s\n", short_id, temp_full_id);
		}
	}
	pc.printf("Part 4 end\n-------------\n");

	/*
	 * PART 5
	 */

	ListPrint(); // Vytisknu cely list
	pc.printf("Part 5 end\n-------------\n");

	/*
	 * PART 6
	 */

	pc.printf("Smazu prvni a posledni prvek\n");

	DevList::get_full_id_at_index((char **) &temp_full_id_ptr, 0);
	pc.printf("prvni    = %s\n", temp_full_id_ptr);
	if((err = DevList::remove_device(temp_full_id_ptr)) != DEVLIST_OK){
		pc.printf("Chyba mazani (kod= %d)\n", err);
	}

	DevList::get_full_id_at_index((char **) &temp_full_id_ptr, DevList::get_list_length() - 1);
	pc.printf("posledni = %s\n", temp_full_id_ptr);
	if((err = DevList::remove_device(temp_full_id_ptr)) != DEVLIST_OK){
		pc.printf("Chyba mazani (kod= %d)\n", err);
	}

	pc.printf("Prvni a posledni smazan.\n");
	ListPrint(); // Vytisknu cely list
	pc.printf("Part 6 end\n-------------\n");

	/*
	 * PART 7
	 */

	pc.printf("Cely list si vemu a ulozim do sebe samotneho, ale tentokrat s parametrem state na nejakou hodnotu\n");
	for(uint32_t i = 0; i < DevList::get_list_length(); i++){
		DevList::get_full_id_at_index((char **) &temp_full_id_ptr, i);
		DevList::get_short_id(&short_id, temp_full_id_ptr);

		pc.printf("pracuju s indexem %d, tj short id=0x%04X a Full ID %s\n", i, short_id, temp_full_id_ptr);
		DevList::add_device(NULL, temp_full_id_ptr, 0);
		DevList::set_state(temp_full_id_ptr, (StateEnum_TypeDef)i);
	}

	pc.printf("-------------\n");
	ListPrint(); // Vytisknu cely list
	pc.printf("Part 7 end\n-------------\n");

	/*
	 * PART 8
	 */
	pc.printf("Cely list si vemu a ulozim do sebe samotneho, ale tentokrat s parametrem save a interface.\n");
	pc.printf("Polozky listu by si mely zachovat state nastaveny v predchozim kroku.\n");
	for(uint32_t i = 0; i < DevList::get_list_length(); i++){
		DevList::get_full_id_at_index((char **) &temp_full_id_ptr, i);

		pc.printf("pracuju s indexem %d, tj. zarizeni %s\n", i, temp_full_id_ptr);
		DevList::add_device(NULL, temp_full_id_ptr, 1);
		DevList::set_itf(temp_full_id_ptr, (ItfEnum_TypeDef) i);
	}

	pc.printf("-------------\n");
	ListPrint(); // Vytisknu cely list
	pc.printf("Part 8 end\n-------------\n");

	/*
	 * PART 9
	 */
	pc.printf("Nyni mam cely devlist ulozeny na flashce i v ramce. Pridam do devlistu par zarizeni pouze v RAMce.");
	// TODO

	// todo: AZ BUDE PRVNI PULKA VE FLASHCE A DRUHA V RAMCE
	// SMAZAT POSLEDNI ve flashce a prvni v ramce
	// mozna i naopak

	pc.printf("Test done.\n");

	while(true) {
		ledSys = !ledSys;
		wait_ms(200);
	}
}
