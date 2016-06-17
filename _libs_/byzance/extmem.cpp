#include "mbed.h"
#include "extmem.h"

//#define ENABLE_DEBUG

#ifdef ENABLE_DEBUG
Serial mem(PC_6, PC_7); // tx, rx
#endif
 
ExtMem::ExtMem(struct external_spiflash spiflash):extflash(PB_5, PB_4, PB_3, PD_7, 64000000){

	memtype = EXTMEM_SPIFLASH;

	spi_settings = spiflash;
}

/*
ExtMem::ExtMem(struct external_i2ceeprom i2ceeprom){

	memtype = ExtMem_I2CEEPROM;

	i2c_settings = i2ceeprom;

	//memcpy((external_i2ceeprom*)i2c_settings, (external_i2ceeprom*)i2ceeprom, sizeof(i2c_settings));
}
*/

char ExtMem::write_data(Extpart_TypeDef part, uint32_t offset, void *data, uint32_t size, bool erase){

	// subsector = nejmenší jednotka, která jde SMAZAT, např. 4 KB
	// sector = největší jednotka, která jde smazat, např. 64 KB
	// page = nejmenší jednotka, která jde ZAPSAT, např. 256 B

	#ifdef ENABLE_DEBUG
	mem.printf("zapis::-----------\n");
	#endif

	uint32_t i = 0;
	uint32_t j = 0;

	uint32_t zacatek_dat = part+offset;
	uint32_t konec_dat = part + offset + size;

	uint32_t pocet_subsectoru = calculate_subsector_index(konec_dat) - calculate_subsector_index(zacatek_dat) + 1;

	uint32_t zacatek_zapisu;
	uint32_t konec_zapisu;
	uint32_t delka_zapisu;

	zacatek_zapisu = zacatek_dat;

	uint32_t nahrazeni_zacatek = 0;
	uint32_t nahrazeni_konec = 0;

	uint32_t zapsano = 0;
	#ifdef ENABLE_DEBUG
	mem.printf("zapis::od adresy 0x%08X do 0x%08X\n", zacatek_dat, konec_dat);
	mem.printf("zapis::je to celkem 0x%08X subsektoru\n", pocet_subsectoru);
	#endif

	/*
	 * PAMĚŤ JE TYPU SPI FLASH
	 */
	if(memtype==EXTMEM_SPIFLASH)
	{

		for(i = 0; i<pocet_subsectoru; i++){
			#ifdef ENABLE_DEBUG
			mem.printf("zapis::---pass %d\n", i);
			mem.printf("zapis::aktualni subsector je od 0x%08X do 0x%08X\n", calculate_subsector_begin(zacatek_zapisu), calculate_subsector_begin(zacatek_zapisu)+spi_settings.subsector_size);
			#endif

			// pokud je konec čtení jinde, než na konci stránky
			if(konec_dat<=calculate_subsector_begin(zacatek_zapisu)+spi_settings.subsector_size){
				konec_zapisu = konec_dat;
			} else {
				konec_zapisu = calculate_subsector_begin(zacatek_zapisu)+spi_settings.subsector_size;
			}

			delka_zapisu = konec_zapisu - zacatek_zapisu;

			#ifdef ENABLE_DEBUG
			mem.printf("zapis::my zapisujeme od 0x%08X do 0x%08X\n", zacatek_zapisu, konec_zapisu);
			mem.printf("zapis::my zapisujeme %d (B)\n", delka_zapisu);
			#endif

			for(j=0; j<16; j++){
				//mem.printf("zapis::::cteni stranky %02d od adresy 0x%08X\n", j, calculate_subsector_begin(zacatek_zapisu) + j*256);
				extflash.read(calculate_subsector_begin(zacatek_zapisu) + j*256, subsectorBuffer + j*256, 256);
			}

			#ifdef ENABLE_DEBUG
			mem.printf("zapis::mazani subsektoru v adrese 0x%08X\n", zacatek_zapisu);
			#endif

			if(erase==1){
				extflash.eraseSubsector(zacatek_zapisu);
			}

			nahrazeni_zacatek = zacatek_zapisu - calculate_subsector_begin(zacatek_zapisu);
			nahrazeni_konec = nahrazeni_zacatek + delka_zapisu;

			#ifdef ENABLE_DEBUG
			mem.printf("zapis::::nahrazeni zacatek %d, konec %d\n", nahrazeni_zacatek, nahrazeni_konec);
			#endif
			//mem.printf("zapis::::data = %d\n", data + i*4096);

			memcpy((subsectorBuffer+nahrazeni_zacatek), (char*)((char*)data + zapsano), nahrazeni_konec - nahrazeni_zacatek);

			for(j=0; j<16; j++){
				//mem.printf("zapis::::zapis stranky %02d od adresy 0x%08X\n", j, calculate_subsector_begin(zacatek_zapisu) + j*256);
				extflash.write(calculate_subsector_begin(zacatek_zapisu) + j*256, subsectorBuffer + j*256, 256);
			}

			zapsano += delka_zapisu;
			zacatek_zapisu += delka_zapisu;
		}

		#ifdef ENABLE_DEBUG
		mem.printf("zapis::------------\n");
		#endif

	}

	/*
	* PAMĚŤ JE TYPU EEPROM
	*/
	else if(memtype==EXTMEM_I2CEEPROM)
	{

	}
	else
	{
		return 1;
	}

	return 0;
}

char ExtMem::read_data(Extpart_TypeDef part, uint32_t offset, void *data, uint32_t size){

	// subsector = nejmenší jednotka, která jde SMAZAT, např. 4 KB
	// sector = největší jednotka, která jde smazat, např. 64 KB
	// page = nejmenší jednotka, která jde ZAPSAT, např. 256 B

	#ifdef ENABLE_DEBUG
	mem.printf("cteni::-----------\n");
	#endif

	uint32_t i = 0;

	uint32_t zacatek_dat = part+offset;
	uint32_t konec_dat = part + offset + size;

	uint32_t pocet_stranek = calculate_page_index(konec_dat) - calculate_page_index(zacatek_dat) + 1;

	uint32_t zacatek_cteni;
	uint32_t konec_cteni;
	uint32_t delka_cteni;

	uint32_t precteno = 0;

	zacatek_cteni = zacatek_dat;

	#ifdef ENABLE_DEBUG
	mem.printf("cteni::od adresy 0x%08X do 0x%08X\n", zacatek_dat, konec_dat);
	mem.printf("cteni::je to celkem 0x%08X stranek\n", pocet_stranek);
	#endif

	/*
	 * PAMĚŤ JE TYPU SPI FLASH
	 */
	if(memtype==EXTMEM_SPIFLASH)
	{

		for(i = 0; i<pocet_stranek; i++){
			#ifdef ENABLE_DEBUG
			mem.printf("cteni::---pass %d\n", i);
			mem.printf("cteni::aktualni stranka je od 0x%08X do 0x%08X\n", calculate_page_begin(zacatek_cteni), calculate_page_begin(zacatek_cteni)+spi_settings.page_size);
			#endif

			/*
			// pokud je začátek čtení jinde, než na začátku stránky
			if(zacatek_cteni>calculate_page_begin(zacatek_cteni)){
				zacatek_cteni = calculate_page_begin(zacatek_cteni);
			}
			*/

			// pokud je konec čtení jinde, než na konci stránky
			if(konec_dat<=calculate_page_begin(zacatek_cteni)+spi_settings.page_size){
				konec_cteni = konec_dat;
			} else {
				konec_cteni = calculate_page_begin(zacatek_cteni)+spi_settings.page_size;
			}

			delka_cteni = konec_cteni - zacatek_cteni;

			#ifdef ENABLE_DEBUG
			mem.printf("cteni::my cteme od 0x%08X do 0x%08X\n", zacatek_cteni, konec_cteni);
			mem.printf("cteni::my cteme %d (B)\n", delka_cteni);
			#endif

			extflash.read(zacatek_cteni, ((char*)data + precteno), delka_cteni);

			precteno += delka_cteni;
			zacatek_cteni += delka_cteni;
		}

		#ifdef ENABLE_DEBUG
		mem.printf("cteni::------------\n");
		#endif

	}

	/*
	* PAMĚŤ JE TYPU EEPROM
	*/
	else if(memtype==EXTMEM_I2CEEPROM)
	{

	}
	else

	/*
	 *  paměť je nějaký megačudo typ
	 */
	{
		return 1;
	}

	return 0;
}

char ExtMem::format(void){
	extflash.eraseChip();
	return 0;
}

char ExtMem::erase_subsectors(uint32_t start_index, uint32_t counter){

	uint32_t i = 0;

	for(i = 0; i<counter; i++){
		#ifdef ENABLE_DEBUG
		mem.printf("::erasing subsector on addr=0x%08X\n", (start_index + i)*spi_settings.subsector_size);
		#endif
		extflash.eraseSubsector((start_index + i)*spi_settings.subsector_size);
	}

	return 0;
}

char ExtMem::erase_sectors(uint32_t start_index, uint32_t counter){
	uint32_t i = 0;

	for(i = 0; i<counter; i++){
		#ifdef ENABLE_DEBUG
		mem.printf("::erasing sector on addr=0x%08X\n", (start_index + i)*spi_settings.sector_size);
		#endif
		extflash.eraseSubsector((start_index + i)*spi_settings.sector_size);
	}

	return 0;
}

uint32_t ExtMem::calculate_subsector_index(uint32_t address){
	uint32_t index = 0;

	// zjistí, v jakém subsektoru se adresa nachází
	index = address/(spi_settings.subsector_size);

	// pokud data čouhají do dalšího subsektoru, tak se index inkrementuje
	//if(address%(spi_settings.subsector_size)) index++;

	return index;
}

uint32_t ExtMem::calculate_sector_index(uint32_t address){
	uint32_t index = 0;

	// zjistí, v jakém subsektoru se adresa nachází
	index = address/(spi_settings.sector_size);

	// pokud data čouhají do dalšího subsektoru, tak se index inkrementuje
	//if(address%(spi_settings.sector_size)) index++;

	return index;
}

uint32_t ExtMem::calculate_page_index(uint32_t address){
	uint32_t index = 0;

	// zjistí, v jakém subsektoru se adresa nachází
	index = address/(spi_settings.page_size);

	// pokud data čouhají do dalšího subsektoru, tak se index inkrementuje
	//if(address%(spi_settings.page_size)) index++;

	return index;
}

inline uint32_t ExtMem::calculate_subsector_begin(uint32_t address){
	return ((address/(spi_settings.subsector_size))*spi_settings.subsector_size);
}

inline uint32_t ExtMem::calculate_sector_begin(uint32_t address){
	return ((address/(spi_settings.sector_size)*spi_settings.sector_size));
}

inline uint32_t ExtMem::calculate_page_begin(uint32_t address){
	return ((address/(spi_settings.page_size)*spi_settings.page_size));
}


/*
 *
 */
bool ExtMem::check_ok(void){

	char manID = 0;
	char memType = 0;
	char memCap = 0;

	extflash.get_jedec_id(&manID, &memType, &memCap);

	if(spi_settings.manID != manID) return 0;
	if(spi_settings.memType != memType) return 0;
	if(spi_settings.memCap != memCap) return 0;

	return 1;
}
