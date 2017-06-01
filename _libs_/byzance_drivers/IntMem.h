#ifndef INTMEM_H
#define INTMEM_H

#if defined(TARGET_BYZANCE_YODAG2) || \
    defined(TARGET_BYZANCE_YODAG3E) || \
    defined(TARGET_BYZANCE_WRLSKITG2) || \
    defined(TARGET_BYZANCE_BUSKITG2)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "intmem_config.h"

// todo: skutečně nutné?
#if !defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) && \
	!defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER) && \
	!defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) && \
	!defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
	#include "mbed.h"
	#include "byzance_debug.h"
	#include "ByzanceLogger.h"
#endif

#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
#include "stm32f4xx_hal.h"
#elif	defined(TARGET_BYZANCE_WRLSKITG2) || \
		defined(TARGET_BYZANCE_BUSKITG2)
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
	INTMEM_OK				= 0x00, // ok
	INTMEM_LOCKED			= 0x01, // memory is locked
	INTMEM_ERASE_ERROR		= 0x02, // unsuccesfull erase
	INTMEM_WRITE_ERROR		= 0x03, // unsuccesfull write
	INTMEM_READ_ERROR		= 0x04, // unsuccesfull read
	INTMEM_BAD_ADDR			= 0x05,	// bad address to read or write
	INTMEM_DATA_BIG			= 0x06, // data are to big for write into given address
	INTMEM_ERROR			= 0xFF
} IntMem_t;

#if defined(TARGET_BYZANCE_YODAG2)
// bank 1
#define ADDR_FLASH_SECTOR_0     ((uint32_t)0x08000000) /* Base @ of Sector 0, 16 Kbyte */
#define ADDR_FLASH_SECTOR_1     ((uint32_t)0x08004000) /* Base @ of Sector 1, 16 Kbyte */
#define ADDR_FLASH_SECTOR_2     ((uint32_t)0x08008000) /* Base @ of Sector 2, 16 Kbyte */
#define ADDR_FLASH_SECTOR_3     ((uint32_t)0x0800C000) /* Base @ of Sector 3, 16 Kbyte */
#define ADDR_FLASH_SECTOR_4     ((uint32_t)0x08010000) /* Base @ of Sector 4, 64 Kbyte */
#define ADDR_FLASH_SECTOR_5     ((uint32_t)0x08020000) /* Base @ of Sector 5, 128 Kbyte */
#define ADDR_FLASH_SECTOR_6     ((uint32_t)0x08040000) /* Base @ of Sector 6, 128 Kbyte */
#define ADDR_FLASH_SECTOR_7     ((uint32_t)0x08060000) /* Base @ of Sector 7, 128 Kbyte */
#endif

#if	defined(TARGET_BYZANCE_YODAG3E)
#define ADDR_FLASH_SECTOR_8     ((uint32_t)0x08080000) /* Base @ of Sector 8, 128 Kbyte */
#define ADDR_FLASH_SECTOR_9     ((uint32_t)0x080A0000) /* Base @ of Sector 9, 128 Kbyte */
#define ADDR_FLASH_SECTOR_10	((uint32_t)0x080C0000) /* Base @ of Sector 10, 128 Kbyte */
#define ADDR_FLASH_SECTOR_11	((uint32_t)0x080E0000) /* Base @ of Sector 11, 128 Kbyte */

// bank 2
#define ADDR_FLASH_SECTOR_12	((uint32_t)0x08100000) /* Base @ of Sector 12, 16 Kbyte */
#define ADDR_FLASH_SECTOR_13	((uint32_t)0x08104000) /* Base @ of Sector 13, 16 Kbyte */
#define ADDR_FLASH_SECTOR_14	((uint32_t)0x08108000) /* Base @ of Sector 14, 16 Kbyte */
#define ADDR_FLASH_SECTOR_15	((uint32_t)0x0810C000) /* Base @ of Sector 15, 16 Kbyte */
#define ADDR_FLASH_SECTOR_16	((uint32_t)0x08110000) /* Base @ of Sector 16, 64 Kbyte */
#define ADDR_FLASH_SECTOR_17	((uint32_t)0x08120000) /* Base @ of Sector 17, 128 Kbyte */
#define ADDR_FLASH_SECTOR_18	((uint32_t)0x08140000) /* Base @ of Sector 18, 128 Kbyte */
#define ADDR_FLASH_SECTOR_19	((uint32_t)0x08160000) /* Base @ of Sector 19, 128 Kbyte */
#define ADDR_FLASH_SECTOR_20	((uint32_t)0x08180000) /* Base @ of Sector 20, 128 Kbyte */
#define ADDR_FLASH_SECTOR_21	((uint32_t)0x08A00000) /* Base @ of Sector 21, 128 Kbyte */
#define ADDR_FLASH_SECTOR_22	((uint32_t)0x08C00000) /* Base @ of Sector 22, 128 Kbyte */
#define ADDR_FLASH_SECTOR_23	((uint32_t)0x08E00000) /* Base @ of Sector 23, 128 Kbyte */
#endif

#define ADDR_FLASH_DEVICE_PAGE_SIZE  ((uint32_t)2048)
  
enum{
  FLASHIF_PROTECTION_NONE         = 0x0,
  FLASHIF_PROTECTION_PCROPENABLED = 0x1,
  FLASHIF_PROTECTION_WRPENABLED   = 0x2,
  FLASHIF_PROTECTION_RDPENABLED   = 0x4,
};

// Define bitmap representing user flash area that could be write protected (check restricted to pages 8-39)
#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
#define FLASH_SECTOR_TO_BE_PROTECTED (OB_WRP_SECTOR_0 | OB_WRP_SECTOR_1 | OB_WRP_SECTOR_2 | OB_WRP_SECTOR_3 |\
                                      OB_WRP_SECTOR_4 | OB_WRP_SECTOR_5 | OB_WRP_SECTOR_6 | OB_WRP_SECTOR_7 )
#endif

class IntMem {

public:

    /** Unlocks Flash for write access
      *
      * @param  None
      * @return None
      */
	static IntMem_t	init(void);

	/** This function does
      *
      * @param  StartAddress
      * @param  EndAddress
      * @return 0: user flash area successfully erased
      * @return 1: error occurred
      */
	static IntMem_t	erase(uint32_t StartAddress, uint32_t EndAddress);

	/** This function does
     *
     * @param  FlashAddress
     * @param  Data
     * @param  DataLength
     * @return 0: user flash area successfully erased
     * @return 1: error occurred
     */
	static IntMem_t	write(uint32_t FlashAddress, uint8_t* Data, uint32_t DataLength);

	/** This function does
      *
      * @param part
      * @param offset
      * @param data
      * @param size
      * @return 0:
      * @return 1:
      */
	static IntMem_t	read_data(uint32_t part, uint32_t offset, void *data, uint32_t size);

	/*
	 * TODO: implement
	 */
	 
	 /** Returns the write protection status of user flash area.
      *
      * @param  None
      * @return 0: No write protected sectors inside the user flash area
      * @return 1: Some sectors inside the user flash area are write protected
      */
	static IntMem_t	get_write_protection_status(void);
	
	/** Configure the write protection status of user flash area.
      * 
      * @param  modifier DISABLE or ENABLE the protection
      * @return HAL_StatusTypeDef HAL_OK if change is applied.
      */
	static IntMem_t	write_protection_config(uint32_t modifier);
	
	/** This function does
     *
     * @param address
     * @param offset
     * @param data
     * @param size
     * @param erase
     * @return 0:
     * @return 1:
     */
	static IntMem_t write_data(const uint32_t address, const uint32_t offset, const void *data, const uint32_t size, const bool erase = true);

protected:
  #if	defined(TARGET_BYZANCE_YODAG2) || \
		defined(TARGET_BYZANCE_YODAG3E)
	// todo: navratova hodnota
	static uint32_t get_sector(uint32_t Address);
  #endif

  #if	defined(TARGET_BYZANCE_WRLSKITG2) || \
		defined(TARGET_BYZANCE_BUSKITG2)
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
};

#endif /* TARGETS DEFINED */

#endif /* INTMEM_H */
