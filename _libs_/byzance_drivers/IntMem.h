#ifndef INTMEM_H
#define INTMEM_H

#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if !defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)&&!defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER)&&!defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
	#include "byzance_debug.h"
	#include "ByzanceLogger.h"
#endif

#if defined(TARGET_BYZANCE_YODAG2)
#include "stm32f4xx_hal.h"
#elif defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
#include "stm32f0xx_hal.h"
#else
#error "Target not defined in IntMem.h"
#endif

#ifndef INTMEM_DEBUGGING
#define INTMEM_DEBUGGING_LEVEL				DEBUG_LEVEL_NONE
#endif

#if INTMEM_DEBUGGING
	#if INTMEM_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define INTMEM_LOG(...);			ByzanceLogger::log(__VA_ARGS__);
	#else
		#define INTMEM_LOG(...);			{}
	#endif

	#if INTMEM_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define INTMEM_ERROR(...);			ByzanceLogger::error(__VA_ARGS__);
	#else
		#define INTMEM_ERROR(...);			{}
	#endif

	#if INTMEM_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define INTMEM_WARNING(...);		ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define INTMEM_WARNING(...);		{}
	#endif

	#if INTMEM_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define INTMEM_INFO(...);			ByzanceLogger::info(__VA_ARGS__);
	#else
		#define INTMEM_INFO(...);			{}
	#endif

	#if INTMEM_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define INTMEM_DEBUG(...);			ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define INTMEM_DEBUG(...);			{}
	#endif

	#if INTMEM_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define INTMEM_TRACE(...);			ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define INTMEM_TRACE(...);			{}
	#endif

#else
	#define INTMEM_LOG(...);				{}
	#define INTMEM_ERROR(...);				{}
	#define INTMEM_WARNING(...);			{}
	#define INTMEM_INFO(...);				{}
	#define INTMEM_DEBUG(...);				{}
	#define INTMEM_TRACE(...);				{}
#endif

typedef enum : unsigned char {
	INTMEM_OK				= 0x00, // vše ok
	INTMEM_LOCKED			= 0x01, // pamet je hardwarove zamkla
	INTMEM_ERASE_ERROR		= 0x02, // nepodarilo se mazani
	INTMEM_WRITE_ERROR		= 0x03,
	INTMEM_OVERLAP			= 0x04,	// zapisuju, kam nemam
	INTMEM_ERROR			= 0xFF
} IntMem_t;

#if defined(TARGET_BYZANCE_YODAG2)
#define ADDR_FLASH_SECTOR_0     ((uint32_t)0x08000000) /* Base @ of Sector 0, 16 Kbyte */
#define ADDR_FLASH_SECTOR_1     ((uint32_t)0x08004000) /* Base @ of Sector 1, 16 Kbyte */
#define ADDR_FLASH_SECTOR_2     ((uint32_t)0x08008000) /* Base @ of Sector 2, 16 Kbyte */
#define ADDR_FLASH_SECTOR_3     ((uint32_t)0x0800C000) /* Base @ of Sector 3, 16 Kbyte */
#define ADDR_FLASH_SECTOR_4     ((uint32_t)0x08010000) /* Base @ of Sector 4, 64 Kbyte */
#define ADDR_FLASH_SECTOR_5     ((uint32_t)0x08020000) /* Base @ of Sector 5, 128 Kbyte */
#define ADDR_FLASH_SECTOR_6     ((uint32_t)0x08040000) /* Base @ of Sector 6, 128 Kbyte */
#define ADDR_FLASH_SECTOR_7     ((uint32_t)0x08060000) /* Base @ of Sector 7, 128 Kbyte */
#endif

#define ADDR_FLASH_DEVICE_PAGE_SIZE  ((uint32_t)2048)

#define ADDR_MCU_FLASH_START ((uint32_t)0x08000000)

/*
enum 
{
  FLASHIF_OK = 0,
  FLASHIF_ERASEKO,
  FLASHIF_WRITINGCTRL_ERROR,
  FLASHIF_WRITING_ERROR
};
*/
  
enum{
  FLASHIF_PROTECTION_NONE         = 0x0,
  FLASHIF_PROTECTION_PCROPENABLED = 0x1,
  FLASHIF_PROTECTION_WRPENABLED   = 0x2,
  FLASHIF_PROTECTION_RDPENABLED   = 0x4,
};

#if defined(TARGET_BYZANCE_YODAG2)
	#ifndef USER_FLASH_END_ADDRESS
	#define USER_FLASH_END_ADDRESS        0x0807FFFF // 512 KiB
	#endif
#elif defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	#ifndef USER_FLASH_END_ADDRESS
	#define USER_FLASH_END_ADDRESS        0x0803FFFF // 256 KiB
	#endif
#else
	#error "Target not defined in intmem";
#endif

// Define the user application size
#ifndef USER_FLASH_SIZE
#define USER_FLASH_SIZE   (USER_FLASH_END_ADDRESS - APPLICATION_ADDRESS + 1)
#endif

#if defined(TARGET_BYZANCE_YODAG2)
  // Define the address from where user application will be loaded.
  #ifndef APPLICATION_ADDRESS
  #define APPLICATION_ADDRESS   (uint32_t)0x08010000
  #endif
#elif defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
  // Define the address from where user application will be loaded.
  #ifndef APPLICATION_ADDRESS
  #define APPLICATION_ADDRESS   (uint32_t)0x08004000
  #endif
#else
	#error "Target not defined in intmem";
#endif

#ifndef FLASH_BEGIN_ADDRESS
#define FLASH_BEGIN_ADDRESS   (uint32_t)0x08000000
#endif

// Define bitmap representing user flash area that could be write protected (check restricted to pages 8-39)

#if defined(TARGET_BYZANCE_YODAG2)
#define FLASH_SECTOR_TO_BE_PROTECTED (OB_WRP_SECTOR_0 | OB_WRP_SECTOR_1 | OB_WRP_SECTOR_2 | OB_WRP_SECTOR_3 |\
                                      OB_WRP_SECTOR_4 | OB_WRP_SECTOR_5 | OB_WRP_SECTOR_6 | OB_WRP_SECTOR_7 )
#endif

class IntMem {

public:
	static IntMem_t	init(void);
	static IntMem_t	erase(uint32_t StartAddress, uint32_t EndAddress);
	static IntMem_t	write(uint32_t FlashAddress, uint8_t* Data, uint32_t DataLength);
	static IntMem_t	read_data(uint32_t part, uint32_t offset, void *data, uint32_t size);

	/*
	 * TODO: implement
	 */
	static IntMem_t	get_write_protection_status(void);
	static IntMem_t	write_protection_config(uint32_t modifier);

	static IntMem_t write_data(const uint32_t address, const uint32_t offset, const void *data, const uint32_t size, const bool erase = true);

protected:
  #if defined(TARGET_BYZANCE_YODAG2)
	// todo: navratova hodnota
	static uint32_t get_sector(uint32_t Address);
  #endif

  #if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	// todo: navratova hodnota
	static uint32_t calculate_page_index(uint32_t address);
	static inline uint32_t calculate_page_begin(uint32_t address);
  #endif

private:
    /*
     * Private constructor and destructor
     */

	IntMem() {};
	~IntMem() {};

	//char IntMem::_page_buffer[FLASH_PAGE_SIZE];
	//char* _page_buffer;
};

#endif

#endif
