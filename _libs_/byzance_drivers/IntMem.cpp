#include "IntMem.h"

#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_BUSKITG2)|| defined(TARGET_BYZANCE_WRLSKITG2)

/**
  * @brief  Unlocks Flash for write access
  * @param  None
  * @retval None
  */
IntMem_t IntMem::init(void)
{ 
	INTMEM_TRACE("intmem: init begin\n");

	HAL_FLASH_Unlock();

	// Clear pending flags (if any)
	#if defined(TARGET_BYZANCE_YODAG2)
		__HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR | FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);
	#endif

	#if defined(TARGET_BYZANCE_WRLSKITG2)|| defined(TARGET_BYZANCE_BUSKITG2)
		__HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_PGERR | FLASH_FLAG_WRPERR);
	#endif

	INTMEM_TRACE("intmem: init end\n");

	return INTMEM_OK;

}

/**
  * @brief  This function does
  * @param  StartAddress
  * @param  EndAddress
  * @retval 0: user flash area successfully erased
  *         1: error occurred
  */
IntMem_t IntMem::erase(uint32_t StartAddress, uint32_t EndAddress)
{

	INTMEM_TRACE("intmem: erase begin\n");

	// there are sectors in Cortex M4 and pages in Cortex M0

	uint32_t start;
	uint32_t error;
	FLASH_EraseInitTypeDef pEraseInit;

	uint32_t num = 0;

	// Unlock the Flash to enable the flash control register access
	IntMem::init();

	#if defined(TARGET_BYZANCE_YODAG2)

	// Get the sector where starts the user flash area
	start = IntMem::get_sector(StartAddress);
	num = (IntMem::get_sector(EndAddress) - start)+1;

	pEraseInit.TypeErase = TYPEERASE_SECTORS;
	pEraseInit.Sector = start;
	pEraseInit.NbSectors = num;
	pEraseInit.VoltageRange = VOLTAGE_RANGE_3;
	#endif

	#if defined(TARGET_BYZANCE_WRLSKITG2)|| defined(TARGET_BYZANCE_BUSKITG2)

	INTMEM_DEBUG("intmem: StartAddress=0x%08X, EndAddress=0x%08X\n", StartAddress, EndAddress);


	start = StartAddress;
	num = (EndAddress - StartAddress)/ADDR_FLASH_DEVICE_PAGE_SIZE;
	if((EndAddress - StartAddress)%ADDR_FLASH_DEVICE_PAGE_SIZE) {
		num++;
		INTMEM_DEBUG("intmem: num++\n");
	}


	INTMEM_DEBUG("intmem: start=0x%08X, pages=%d, page_size=\n", start, num, ADDR_FLASH_DEVICE_PAGE_SIZE);
	pEraseInit.TypeErase = FLASH_TYPEERASE_PAGES;
	pEraseInit.PageAddress = start;
	pEraseInit.NbPages = num;

	INTMEM_DEBUG("intmem: PageAddress=0x%08X, NbPages=%d\n", pEraseInit.PageAddress, pEraseInit.NbPages);
	#endif
    
	if (HAL_FLASHEx_Erase(&pEraseInit, &error) != HAL_OK)
	{
		// error occurred while page erase
		INTMEM_ERROR("intmem: erase error=0x%08X\n", error);
		return INTMEM_ERASE_ERROR;
	}

	INTMEM_TRACE("intmem: erase end\n");

	return INTMEM_OK;
}

/**
  * @brief  This function does
  * @param
  * @param
  * @param
  * @param
  * @retval 0:
  *         1:
  */
IntMem_t IntMem::read_data(uint32_t part, uint32_t offset, void *data, uint32_t size){

	INTMEM_TRACE("intmem: read_data begin\n");

	// TODO: přidat podmínku, která kontroluje, jestli čtu v rámci FLASH paměti
	// TODO: přidat podmínku, co kontroluje návratovou hodnotu z memcpy a případně vrátí error
	// TODO: skutecne tu musi byt memcpy? Nestaci udelat pointer, pres ktery to pujde ven?
	// ByzanceLogger::log("Ctu %d bytu od adresy 0x%08X\n", size, part+offset);
	memcpy((uint8_t*)data, (void*)(part+offset), size);

	INTMEM_TRACE("intmem: read_data end\n");

	return INTMEM_OK;
}

/**
  * @brief  Returns the write protection status of user flash area.
  * @param  None
  * @retval 0: No write protected sectors inside the user flash area
  *         1: Some sectors inside the user flash area are write protected
  */
/*
uint16_t IntMem::get_write_protection_status(void)
{
	// protected
	uint32_t prot = 0xFFF;
	FLASH_OBProgramInitTypeDef OptionsBytesStruct;

	// Unlock the Flash to enable the flash control register access
	//HAL_FLASH_Unlock();

	// Check if there are write protected sectors inside the user flash area
	HAL_FLASHEx_OBGetConfig(&OptionsBytesStruct);

	// Lock the Flash to disable the flash control register access
	// (recommended to protect the FLASH memory against possible unwanted operation)
	//HAL_FLASH_Lock();

	// Get pages already write protected
	#if defined(TARGET_BYZANCE_YODAG2)
	prot = ~(OptionsBytesStruct.WRPSector) & FLASH_SECTOR_TO_BE_PROTECTED;
	#endif

	prot = ~(OptionsBytesStruct.WRPPage) & FLASH_PAGE_TO_BE_PROTECTED;

	// Check if desired pages are already write protected
	if(prot != 0)
	{
		// Some sectors inside the user flash area are write protected
		return FLASHIF_PROTECTION_WRPENABLED;
	}
	else
	{
		// No write protected sectors inside the user flash area
		return FLASHIF_PROTECTION_NONE;
	}
}
*/
  
#if defined(TARGET_BYZANCE_YODAG2)
/**
  * @brief  Gets the sector of a given address.
  *         Sector only works on Cortex M4, M0 has pages.
  * @param  Address: Flash address
  * @retval The sector of a given address
  */

uint32_t IntMem::get_sector(uint32_t Address)
{

	INTMEM_TRACE("intmem: get_sector begin\n");

	uint32_t sector = 0;

	// YODAG2 má 8 různě velkých stránek

	if((Address < ADDR_FLASH_SECTOR_1) && (Address >= ADDR_FLASH_SECTOR_0))
	{
	sector = FLASH_SECTOR_0;
	}
	else if((Address < ADDR_FLASH_SECTOR_2) && (Address >= ADDR_FLASH_SECTOR_1))
	{
	sector = FLASH_SECTOR_1;
	}
	else if((Address < ADDR_FLASH_SECTOR_3) && (Address >= ADDR_FLASH_SECTOR_2))
	{
	sector = FLASH_SECTOR_2;
	}
	else if((Address < ADDR_FLASH_SECTOR_4) && (Address >= ADDR_FLASH_SECTOR_3))
	{
	sector = FLASH_SECTOR_3;
	}
	else if((Address < ADDR_FLASH_SECTOR_5) && (Address >= ADDR_FLASH_SECTOR_4))
	{
	sector = FLASH_SECTOR_4;
	}
	else if((Address < ADDR_FLASH_SECTOR_6) && (Address >= ADDR_FLASH_SECTOR_5))
	{
	sector = FLASH_SECTOR_5;
	}
	else if((Address < ADDR_FLASH_SECTOR_7) && (Address >= ADDR_FLASH_SECTOR_6))
	{
	sector = FLASH_SECTOR_6;
	}

	else/*(Address < FLASH_END_ADDR) && (Address >= ADDR_FLASH_SECTOR_7))*/
	{
	sector = FLASH_SECTOR_7;
	}

	// pro Cortex M0 tato funkce vůbec není potřeba
	// protože se používá akorát při mazání a M0 maže po stránkách (nikoliv sektorech)
	// a parametrem není číslo sektoru, ale přímo adresa stránky

	INTMEM_TRACE("intmem: get_sector end\n");

	return sector;
}
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
/**
  * @brief  Gets the page index belonging to a given address
  * @param  address: Flash address
  * @retval The page index of a given address
  */
uint32_t IntMem::calculate_page_index(uint32_t address)
{
	INTMEM_TRACE("intmem: calculate_page_index begin\n");

	uint32_t index = 0;
	index = (address-INTMEM_BEGIN)/(ADDR_FLASH_DEVICE_PAGE_SIZE);

	INTMEM_TRACE("intmem: calculate_page_index end\n");

	return index;
}

/**
  * @brief  Gets the begin address of belonging page
  * @param  address: Flash address
  * @retval The begin address of the page
  */
inline uint32_t IntMem::calculate_page_begin(uint32_t address){

	INTMEM_TRACE("intmem: calculate_page_begin\n");

	return ((address/(ADDR_FLASH_DEVICE_PAGE_SIZE)*ADDR_FLASH_DEVICE_PAGE_SIZE));
}
#endif

/**
  * @brief  Configure the write protection status of user flash area.
  * @param  modifier DISABLE or ENABLE the protection
  * @retval HAL_StatusTypeDef HAL_OK if change is applied.
  */
/*
HAL_StatusTypeDef FLASH_If_WriteProtectionConfig(uint32_t modifier)
{
	uint32_t protect = 0xFFF;
	FLASH_OBProgramInitTypeDef config_new, config_old;
	HAL_StatusTypeDef result = HAL_OK;

	// Get pages write protection status
	HAL_FLASHEx_OBGetConfig(&config_old);

	// The parameter says whether we turn the protection on or off
	config_new.WRPState = modifier;

	// We want to modify only the Write protection
	config_new.OptionType = OPTIONBYTE_WRP;

	// No read protection, keep BOR and reset settings
	config_new.RDPLevel = OB_RDP_LEVEL_0;
	config_new.USERConfig = config_old.USERConfig;
	// Get pages/sectors already write protected

	#if defined(TARGET_BYZANCE_YODAG2)
	protect = config_old.WRPSector | FLASH_SECTOR_TO_BE_PROTECTED;
	#endif

	#if defined(TARGET_BYZANCE_WRLSKITG2)||defined(TARGET_BYZANCE_BUSKITG2)
	protect = config_old.WRPPage | FLASH_PAGE_TO_BE_PROTECTED;
	#endif

  // Unlock the Flash to enable the flash control register access
  HAL_FLASH_Unlock();

  // Unlock the Options Bytes
  //HAL_FLASH_OB_Unlock();
  
  config_new.WRPSector    = protect;
  result = HAL_FLASHEx_OBProgram(&config_new);
  
  return result;
}
*/

/**
  * @brief  This function does
  * @param
  * @param
  * @param
  * @param
  * @param
  * @retval 0:
  *         1:
  */
IntMem_t IntMem::write_data(const uint32_t address, const uint32_t offset, const void *data, const uint32_t size, const bool erase){

	INTMEM_TRACE("intmem: write_data begin\n");

	static FLASH_EraseInitTypeDef EraseInitStruct;

	// zero size is invalid
	if(size == 0){
		INTMEM_ERROR("intmem: write_data error, size is 0\n");
		return INTMEM_BAD_ADDR;
	}

	// data are bigger than intmem
	if (size > INTMEM_SIZEOF){
		INTMEM_ERROR("intmem: write_data error, data are big\n");
		return INTMEM_DATA_BIG;
	}

	// data will overflow intmem during write
	if ((address + offset + size) > INTMEM_BEGIN + INTMEM_SIZEOF){
		INTMEM_ERROR("intmem: write_data error, data overflow flash\n");
		return INTMEM_DATA_BIG;
	}

	// zacatek dat je jinde
	if(address + offset < INTMEM_BEGIN){
		INTMEM_ERROR("intmem: write_data error, data begin is invalid\n");
		return INTMEM_BAD_ADDR;
	}

	// odemče FLASH
	HAL_FLASH_Unlock();
	// todo: kontrolovat navratovou hodnotu

	uint32_t i = 0;
	uint32_t zacatek_zapisu;
	zacatek_zapisu = address+offset;

#if defined(TARGET_BYZANCE_WRLSKITG2) ||  defined(TARGET_BYZANCE_BUSKITG2)

	// todo: alokovat pres malloc a zahodit pomoci free
	// todo: kontrolovat navratovou hodnotu malloc
	//char _page_buffer[FLASH_PAGE_SIZE];

	/*_page_buffer = (char *) malloc(FLASH_PAGE_SIZE * sizeof(char));

	if(_page_buffer == NULL){
		ByzanceLogger::log("[IntMem::write_data] malloc failed\n");


		return HAL_ERROR;
	}*/

	uint32_t j = 0;
	uint32_t page_error = 0;

	uint32_t konec_zapisu;
	uint32_t delka_zapisu;
	uint32_t nahrazeni_zacatek = 0;
	uint32_t zapsano = 0;

	uint32_t pocet_stranek;

	if(erase){
		char *_page_buffer = (char *) malloc(FLASH_PAGE_SIZE * sizeof(char));
		if(_page_buffer == NULL){
			INTMEM_ERROR("intmem: malloc failed\n");
			return INTMEM_WRITE_ERROR;
		}


		// vypočítá počet celých stránek použitých k alokaci
		pocet_stranek = calculate_page_index(address + offset + size) - calculate_page_index(address + offset);
		// pokud data čouhají o nějaký kus přes celý násobek stránek, musí pracovat s celou další stránkou
		if(((address + offset + size) - INTMEM_BEGIN) % FLASH_PAGE_SIZE) {
			pocet_stranek++;
		}


		/*ByzanceLogger::log("FLASH_PAGE_SIZE = %d\n", FLASH_PAGE_SIZE);
		ByzanceLogger::log("Pocet stranek = %d\n", pocet_stranek);
		ByzanceLogger::log("zacatek_zapisu = 0x%08X\n", zacatek_zapisu);*/


		for(i = 0; i < pocet_stranek; i++){
			// pokud je konec čtení jinde, než na konci STRÁNKY
			if((address + offset + size)<=calculate_page_begin(zacatek_zapisu)+FLASH_PAGE_SIZE){
				konec_zapisu = address + offset + size;
			} else {
				konec_zapisu = calculate_page_begin(zacatek_zapisu)+FLASH_PAGE_SIZE;
			}

			// ByzanceLogger::log("konec_zapisu = 0x%08x\n", konec_zapisu);

			delka_zapisu = konec_zapisu - zacatek_zapisu;

			/*
			ByzanceLogger::log("delka zapisu = %d\n", delka_zapisu);
			ByzanceLogger::log("zacatek_subsektoru = 0x%08X\n", calculate_page_begin(zacatek_zapisu));
			*/

			// zde se nacte stranka
			IntMem::read_data(calculate_page_begin(zacatek_zapisu), 0, _page_buffer, FLASH_PAGE_SIZE);


			// zde se premaze stranka
			EraseInitStruct.TypeErase = TYPEERASE_PAGEERASE;
			EraseInitStruct.PageAddress = calculate_page_begin(zacatek_zapisu);
			EraseInitStruct.NbPages = 1;

			if (HAL_FLASHEx_Erase(&EraseInitStruct, &page_error) != HAL_OK) {
				free(_page_buffer);
				INTMEM_ERROR("intmem: HAL_FLASHEx_Erase failed\n");
				return INTMEM_ERASE_ERROR;
			}

			// zde se prepise stranka
			nahrazeni_zacatek = zacatek_zapisu - calculate_page_begin(zacatek_zapisu);
			// ByzanceLogger::log("nahrazeni_zacatek = %d\n", nahrazeni_zacatek);
			memcpy((_page_buffer+nahrazeni_zacatek), (char*)((char*)data + zapsano), delka_zapisu);

			// zde se zapise stranka po 32 bitových slovech do FLASH
			for(j=0; j<(FLASH_PAGE_SIZE/4); j++){
				uint32_t tmp32 = 0;
				memcpy(&tmp32, _page_buffer+j*4, 4);

				// bohužel CortexM0 z nějakého debilního důvodu umí do FLASH programovat jenom 16, 32 a 64bit slova, nikoliv 8bit byte.
				// což vlastně nevadí, protože je to takto aspoň rychlejší
				// ByzanceLogger::log("IntMem:: 0x%08X, j=%d\n", zacatek_zapisu, j);

				if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, calculate_page_begin(zacatek_zapisu)+j*4, tmp32) != HAL_OK) {
					free(_page_buffer);
					INTMEM_ERROR("intmem: HAL_FLASH_Program failed\n");
					 return INTMEM_WRITE_ERROR;
				}
			}
			// ByzanceLogger::log("Zapsano\n");

			uint32_t tmp;
			// zde se zkontroluje zapsana cast dat
			for(j=0; j<(delka_zapisu); j++){
				tmp = *(__IO uint8_t *)(zacatek_zapisu+j);
				if(_page_buffer[nahrazeni_zacatek + j] != tmp){
					free(_page_buffer);
					INTMEM_ERROR("intmem: checking failed\n");
					return INTMEM_WRITE_ERROR;
				}
			}

			// ByzanceLogger::log("kontrola OK\n");
			zapsano += delka_zapisu;
			zacatek_zapisu += delka_zapisu;

			/*
			ByzanceLogger::log("zapsano = %d\n", zapsano);
			ByzanceLogger::log("zacatek_zapisu = 0x%08X\n", zacatek_zapisu);
			*/
		}

		INTMEM_TRACE("intmem: sucessfull->exit\n");
		free(_page_buffer);
		// ByzanceLogger::log("-----------------------\n");

	} else
#else
#warning "Mod automazani zatim neni pro YODAG2 implementovany."
#endif

	{

		// TODO: následující cyklus zapisuje vždy po násobku 4 bytů
		// pokud se budou zapisovat nějaká data, která nejsou o násobku 4 bytů
		// dojde k zapsání víc dat, než je třeba (o 0-3 byty)
		// to by mohlo případně poškodit data, která následují a neměly by být přepsány

		// problém se bude odstraňovat dost netriviálně,
		// protože funkce HAL_FLASH_Program funguje jenom s TYPEPROGRAM_WORD délkou :-(

		// todo: pridat debug warning hlasku, pokud nastala vyse popsana situace

		for (i = 0; i < size/4; i++){

			// tady by to asi slo bez memcpy
			// jenom pomoci pointeru
			uint32_t tmp32 = 0;
			memcpy(&tmp32, (char*)data+i*4, 4);

			// Device voltage range supposed to be [2.7V to 3.6V], the operation will be done by word
			if (HAL_FLASH_Program(TYPEPROGRAM_WORD, zacatek_zapisu, tmp32) == HAL_OK){
				// Increment FLASH destination address
				zacatek_zapisu += 4;
			}else{
				// Error occurred while writing data in Flash memory
				return INTMEM_WRITE_ERROR;
			}
		}
	}

	//HAL_FLASH_Lock();
	return INTMEM_OK;
}
//#endif

#else
#error "Nedefinovany target"
#endif
