#include "IntMem.h"

#include <stdio.h>
#include <string.h>
#include "stm32f0xx_hal.h"

#include "mbed.h"

//#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) || defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) || defined(TARGET_BYZANCE_BUSKITG2)|| defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)

Serial pc1(SERIAL_TX, SERIAL_RX);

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
	// Get the sector where start the user flash area
	start = IntMem::get_sector(StartAddress);
	num = (IntMem::get_sector(EndAddress) - start)+1;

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

	pEraseInit.TypeErase = TYPEERASE_SECTORS;
	pEraseInit.Sector = start;
	pEraseInit.NbSectors = num;
	pEraseInit.VoltageRange = VOLTAGE_RANGE_3;
	#endif

	#if defined(TARGET_BYZANCE_WRLSKIT)|| defined(TARGET_BYZANCE_BUSKIT)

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

  for (i = 0; (i < DataLength) && (FlashAddress <= (USER_FLASH_END_ADDRESS-4)); i++)
  {
    /* Device voltage range supposed to be [2.7V to 3.6V], the operation will
       be done by word */ 
    if (HAL_FLASH_Program(TYPEPROGRAM_WORD, FlashAddress, *(uint32_t*)(Data+i)) == HAL_OK)      
    {
     /* Check the written value */
      if (*(uint32_t*)FlashAddress != *(uint32_t*)(Data+i))
      {
        /* Flash content doesn't match SRAM content */
        return(FLASHIF_WRITINGCTRL_ERROR);
      }
      /* Increment FLASH destination address */
      FlashAddress += 4;
    }
    else
    {
      /* Error occurred while writing data in Flash memory */
      return (FLASHIF_WRITING_ERROR);
    }
  }

  // Lock the Flash to disable the flash control register access
  // (recommended to protect the FLASH memory against possible unwanted operation)
  //HAL_FLASH_Lock();

  return (FLASHIF_OK);
}

char IntMem::read(uint32_t part, uint32_t offset, void *data, uint32_t size){

	// TODO: přidat podmínku, která kontroluje, jestli čtu v rámci FLASH paměti
	// TODO: přidat podmínku, co kontroluje návratovou hodnotu z memcpy a případně vrátí error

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
 * pouze pro data uložené v jedné stránce (2KiB)
 */

//#if defined(TARGET_BYZANCE_WRLSKITG2) ||  defined(TARGET_BYZANCE_BUSKITG2)

char IntMem::write_config_data(uint32_t part, uint32_t offset, void *data, uint32_t size){

	static FLASH_EraseInitTypeDef EraseInitStruct;

	uint32_t page_offset = 0;
	uint32_t i = 0;
	uint32_t page_error = 0;
	uint8_t  flash_page[FLASH_PAGE_SIZE];

	uint8_t znak;

	// odemče FLASH
	HAL_FLASH_Unlock();

	// načte flash page do RAM
	for(i=0; i<(FLASH_PAGE_SIZE); i++){
		flash_page[i] =  *(__IO uint8_t *)(part+i);
	}

	page_offset = (part+offset - ADDR_MCU_FLASH_START)%ADDR_FLASH_PAGE_SIZE;

	// nahradí požadovaný záznam, co se bude později zapisovat
	memcpy(flash_page + page_offset, (uint8_t*)data, size);

	// vymaže FLASH
	EraseInitStruct.TypeErase = TYPEERASE_PAGEERASE;
	EraseInitStruct.PageAddress = part+offset;
	EraseInitStruct.NbPages = 1;

	if (HAL_FLASHEx_Erase(&EraseInitStruct, &page_error) != HAL_OK) {
		return HAL_ERROR;
	}

	// zapíše po 32 bitových slovech do FLASH
	for(i=0; i<(FLASH_PAGE_SIZE/4); i+=4){

		uint32_t tmp32 = 0;
		memcpy(&tmp32, flash_page+i, 4);

		// bohužel CortexM0 z nějakého debilního důvodu umí do FLASH programovat jenom 16, 32 a 64bit slova, nikoliv 8bit byte.
		if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, (part+i), tmp32) != HAL_OK) {
			return HAL_ERROR;
		}
	}

	uint32_t tmp = 0;

	// ověří, že se stránka dobře zapsala
	for(i=0; i<(FLASH_PAGE_SIZE); i++){
		tmp = *(__IO uint8_t *)(part+i);
		if(flash_page[i] != tmp){
			return HAL_ERROR;
		}
	}

	//HAL_FLASH_Lock();

	return HAL_OK;

	return 0;
}
//#endif

//#else
//#warning "Nedefinovany target"
//#endif
