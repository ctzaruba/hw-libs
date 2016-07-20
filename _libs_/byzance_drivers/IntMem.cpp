#include "IntMem.h"

#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_BUSKITG2)|| defined(TARGET_BYZANCE_WRLSKITG2)

#include <stdio.h>
#include <string.h>

// Cortex M0 targets
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
#include "stm32f0xx_hal.h"

// Cortex M3F targets
#elif defined(TARGET_BYZANCE_YODAG2)
#include "stm32f4xx_hal.h"
#endif

#include "mbed.h"

/**
  * @brief  Unlocks Flash for write access
  * @param  None
  * @retval None
  */
void IntMem::init(void)
{ 
	HAL_FLASH_Unlock();

	// Clear pending flags (if any)
	#if defined(TARGET_BYZANCE_YODAG2)
		__HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR | FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);
	#endif

	#if defined(TARGET_BYZANCE_WRLSKIT)|| defined(TARGET_BYZANCE_BUSKIT)
		__HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_PGERR | FLASH_FLAG_WRPERR);
	#endif

}

/**
  * @brief  This function does
  * @param  StartAddress
  * @param  EndAddress
  * @retval 0: user flash area successfully erased
  *         1: error occurred
  */
uint32_t IntMem::erase(uint32_t StartAddress, uint32_t EndAddress)
{
	// there are sectors in Cortex M4 and pages in Cortex M0

	uint32_t start;
	uint32_t error;
	FLASH_EraseInitTypeDef pEraseInit;

	uint32_t num = 0;

	// Unlock the Flash to enable the flash control register access
	IntMem::init();

	#if defined(TARGET_BYZANCE_YODAG2)

	/*
	uint32_t TypeErase;
	Mass erase or sector Erase.
	This parameter can be a value of @ref FLASHEx_Type_Erase

	uint32_t Banks;
	Select banks to erase when Mass erase is enabled.
	This parameter must be a value of @ref FLASHEx_Banks

	uint32_t Sector;
	Initial FLASH sector to erase when Mass erase is disabled.
	This parameter must be a value of @ref FLASHEx_Sectors

	uint32_t NbSectors;
	Number of sectors to be erased.
	This parameter must be a value between 1 and (max number of sectors - value of Initial sector)

	uint32_t VoltageRange;
	The device voltage range which defines the erase parallelism
	This parameter must be a value of @ref FLASHEx_Voltage_Range
	*/

	// Get the sector where starts the user flash area
	start = IntMem::get_sector(StartAddress);
	num = (IntMem::get_sector(EndAddress) - start)+1;

	pEraseInit.TypeErase = TYPEERASE_SECTORS;
	pEraseInit.Sector = start;
	pEraseInit.NbSectors = num;
	pEraseInit.VoltageRange = VOLTAGE_RANGE_3;
	#endif

	#if defined(TARGET_BYZANCE_WRLSKITG2)|| defined(TARGET_BYZANCE_BUSKITG2)

	/*
	uint32_t TypeErase;
	TypeErase: Mass erase or page erase.
	This parameter can be a value of @ref FLASHEx_Type_Erase

	uint32_t PageAddress;
	PageAdress: Initial FLASH page address to erase when mass erase is disabled
	This parameter must be a number between Min_Data = FLASH_BASE and Max_Data = FLASH_BANK1_END

	uint32_t NbPages;
	NbPages: Number of pagess to be erased.
	This parameter must be a value between Min_Data = 1 and Max_Data = (max number of pages - value of initial page)
	*/

	start = StartAddress;
	num = (EndAddress - StartAddress)/ADDR_FLASH_PAGE_SIZE;
	if((EndAddress - StartAddress)%ADDR_FLASH_PAGE_SIZE) num++;

	//pc1.printf("intmem maze = %d stranek od %08X\n", num, StartAddress);

	pEraseInit.TypeErase = FLASH_TYPEERASE_PAGES;
	pEraseInit.PageAddress = start;
	pEraseInit.NbPages = num;
	#endif
    
	if (HAL_FLASHEx_Erase(&pEraseInit, &error) != HAL_OK)
	{
		// error occurred while page erase
		return (1);
	}

	return (0);
}

/**
  * @brief  This function writes a data buffer in flash (data are 32-bit aligned).
  * @note   After writing data buffer, the flash content is checked.
  * @param  FlashAddress: start address for writing data buffer
  * @param  Data: pointer on data buffer
  * @param  DataLength: length of data buffer (unit is 32-bit word)   
  * @retval 0: Data successfully written to Flash memory
  *         1: Error occurred while writing data in Flash memory
  *         2: Written Data in flash memory is different from expected one
  */


uint32_t IntMem::write(uint32_t FlashAddress, uint32_t* Data, uint32_t DataLength)
{
  uint32_t i = 0;

  // Unlock the Flash to enable the flash control register access
  HAL_FLASH_Unlock();

	uint32_t zacatek_zapisu;
	zacatek_zapisu = FlashAddress;

  for (i = 0; i < DataLength; i++)
  {
    // Device voltage range supposed to be [2.7V to 3.6V], the operation will be done by word
    if (HAL_FLASH_Program(TYPEPROGRAM_WORD, zacatek_zapisu, *(uint32_t*)(Data+i)) == HAL_OK)
    {
     // Check the written value

      if (*(uint32_t*)zacatek_zapisu != *(uint32_t*)(Data+i))
      {
        // Flash content doesn't match SRAM content
        return(FLASHIF_WRITINGCTRL_ERROR);
      }

      // Increment FLASH destination address
      zacatek_zapisu += 4;
    }
    else
    {
      // Error occurred while writing data in Flash memory
      return (FLASHIF_WRITING_ERROR);
    }
  }

  // Lock the Flash to disable the flash control register access
  // (recommended to protect the FLASH memory against possible unwanted operation)
  //HAL_FLASH_Lock();

  return (FLASHIF_OK);
}


char IntMem::read_data(uint32_t part, uint32_t offset, void *data, uint32_t size){

	// TODO: přidat podmínku, která kontroluje, jestli čtu v rámci FLASH paměti
	// TODO: přidat podmínku, co kontroluje návratovou hodnotu z memcpy a případně vrátí error
	//pc1.printf("Ctu %d bytu od adresy 0x%08X\n", size, part+offset);
	memcpy((uint8_t*)data, (void*)(part+offset), size);

	return 0;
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
	#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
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

/**
  * @brief  Gets the sector of a given address
  * @param  Address: Flash address
  * @retval The sector of a given address
  */
uint32_t IntMem::get_sector(uint32_t Address)
{
  uint32_t sector = 0;
  
  // YODAG2 má 8 různě velkých stránek
  #if defined(TARGET_BYZANCE_YODAG2)
  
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
  
  #endif
  
  // pro Cortex M0 tato funkce vůbec není potřeba
  // protože se používá akorát při mazání a M0 maže po stránkách (nikoliv sektorech)
  // a parametrem není číslo sektoru, ale přímo adresa stránky
  
  return sector;
}

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) || defined(TARGET_BYZANCE_BUSKITG2)|| defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
/**
  * @brief  Gets the sector of a given address
  * @param  Address: Flash address
  * @retval The sector of a given address
  */
uint32_t IntMem::calculate_page_index(uint32_t address)
{
	uint32_t index = 0;
	index = (address-FLASH_BEGIN_ADDRESS)/(ADDR_FLASH_PAGE_SIZE);

	return index;
}

inline uint32_t IntMem::calculate_page_begin(uint32_t address){
	return ((address/(ADDR_FLASH_PAGE_SIZE)*ADDR_FLASH_PAGE_SIZE));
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

/*
 * zatím pouze pro Cortex M0
 */

char IntMem::write_data(uint32_t address, uint32_t offset, void *data, uint32_t size, bool erase){

	static FLASH_EraseInitTypeDef EraseInitStruct;

	// data pretecou pres FLASH
	// todo: má tu být -4?!
	if ((address + offset + size) > (USER_FLASH_END_ADDRESS-4)){
		return HAL_ERROR;
	}

	// zacatek dat je jinde
	if(address + offset < ADDR_MCU_FLASH_START){
		return HAL_ERROR;
	}

	// odemče FLASH
	HAL_FLASH_Unlock();

	uint32_t i = 0;

	uint32_t zacatek_zapisu;
	zacatek_zapisu = address+offset;

	#if defined(TARGET_BYZANCE_WRLSKITG2) ||  defined(TARGET_BYZANCE_BUSKITG2)
	static char _page_buffer[FLASH_PAGE_SIZE];

	uint32_t j = 0;
	uint32_t page_error = 0;

	uint32_t konec_zapisu;
	uint32_t delka_zapisu;
	uint32_t nahrazeni_zacatek = 0;
	uint32_t zapsano = 0;

	uint32_t pocet_stranek;

	if(erase){
		// vypočítá počet celých stránek použitých k alokaci
		pocet_stranek = calculate_page_index(address + offset + size) - calculate_page_index(address+offset);
		// pokud data čouhají o nějaký kus přes celý násobek stránek, musí pracovat s celou další stránkou
		if(((address + offset + size)-FLASH_BEGIN_ADDRESS)%FLASH_PAGE_SIZE) pocet_stranek++;

		/*
		pc1.printf("FLASH_PAGE_SIZE = %d\n", FLASH_PAGE_SIZE);
		pc1.printf("Pocet stranek = %d\n", pocet_stranek);
		pc1.printf("zacatek_zapisu = 0x%08X\n", zacatek_zapisu);
		*/

		for(i=0; i<pocet_stranek; i++){

			//pc1.printf("...\n");

			// pokud je konec čtení jinde, než na konci STRÁNKY
			if((address + offset + size)<=calculate_page_begin(zacatek_zapisu)+FLASH_PAGE_SIZE){
				konec_zapisu = address + offset + size;
			} else {
				konec_zapisu = calculate_page_begin(zacatek_zapisu)+FLASH_PAGE_SIZE;
			}

			//pc1.printf("konec_zapisu = 0x%08x\n", konec_zapisu);

			delka_zapisu = konec_zapisu - zacatek_zapisu;

			/*
			pc1.printf("delka zapisu = %d\n", delka_zapisu);
			pc1.printf("zacatek_subsektoru = 0x%08X\n", calculate_page_begin(zacatek_zapisu));
			*/

			// zde se nacte stranka
			IntMem::read_data(calculate_page_begin(zacatek_zapisu), 0, _page_buffer, FLASH_PAGE_SIZE);

			// zde se premaze stranka
			EraseInitStruct.TypeErase = TYPEERASE_PAGEERASE;
			EraseInitStruct.PageAddress = calculate_page_begin(zacatek_zapisu);
			EraseInitStruct.NbPages = 1;

			if (HAL_FLASHEx_Erase(&EraseInitStruct, &page_error) != HAL_OK) {
				return HAL_ERROR;
			}

			// zde se prepise stranka
			nahrazeni_zacatek = zacatek_zapisu - calculate_page_begin(zacatek_zapisu);
			//pc1.printf("nahrazeni_zacatek = %d\n", nahrazeni_zacatek);
			memcpy((_page_buffer+nahrazeni_zacatek), (char*)((char*)data + zapsano), delka_zapisu);

			// zde se zapise stranka po 32 bitových slovech do FLASH
			for(j=0; j<(FLASH_PAGE_SIZE/4); j++){

				uint32_t tmp32 = 0;
				memcpy(&tmp32, _page_buffer+j*4, 4);

				// bohužel CortexM0 z nějakého debilního důvodu umí do FLASH programovat jenom 16, 32 a 64bit slova, nikoliv 8bit byte.
				// což vlastně nevadí, protože je to takto aspoň rychlejší
				if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, calculate_page_begin(zacatek_zapisu)+j*4, tmp32) != HAL_OK) {
					return HAL_ERROR;
				}
			}

			//pc1.printf("Zapsano\n");

			uint32_t tmp;
			// zde se zkontroluje zapsana cast dat
			for(j=0; j<(delka_zapisu); j++){
				tmp = *(__IO uint8_t *)(zacatek_zapisu+j);
				if(_page_buffer[nahrazeni_zacatek + j] != tmp){
					return HAL_ERROR;
				}
			}

			//pc1.printf("kontrola OK\n");

			zapsano += delka_zapisu;
			zacatek_zapisu += delka_zapisu;

			/*
			pc1.printf("zapsano = %d\n", zapsano);
			pc1.printf("zacatek_zapisu = 0x%08X\n", zacatek_zapisu);
			*/

		}

		//pc1.printf("-----------------------\n");

	} else
	#else
	#warning "Mod automazani zatim neni pro YODAG2 implementovany."
	#endif

	{

		// TODO: následující cyklus zapisuje vždy po násobku 4 bytů
		// pokud se budou zapisovat nějaká data, která nejsou o násobku 4 bytů
		// dojde k zapsání víc dat, než je třeba (o 0-3 byty)
		// to by mohlo případně poškodit data, která následují a neměly by být přepsány

		// problém se bude odstraňovat dost komplikovaně,
		// protože funkce HAL_FLASH_Program funguje jenom s TYPEPROGRAM_WORD délkou :-(

		/*
		  for (i = 0; i < ((size/4)+1); i++)
		  {

			uint32_t tmp32 = 0;
			memcpy(&tmp32, (uint8_t*)data+i*4, 4);

		    // Device voltage range supposed to be [2.7V to 3.6V], the operation will be done by word
		    if (HAL_FLASH_Program(TYPEPROGRAM_WORD, zacatek_zapisu, tmp32) == HAL_OK)
		    {
		      zacatek_zapisu += 4;
		    }
		    else
		    {
		      // error occurred while writing data in Flash memory
		      return (FLASHIF_WRITING_ERROR);
		    }
		  }
		  */
	}

	//HAL_FLASH_Lock();

	return HAL_OK;

}
//#endif

#else
#error "Nedefinovany target"
#endif
