#ifndef INTMEM_CONFIG_H
#define INTMEM_CONFIG_H

/*
#if !defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)&&!defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER)&&!defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
	#include "mbed.h"
#endif
*/

#include <stdint.h>

#define INTMEM_BEGIN              	(uint32_t)0x08000000 //   0 MiB

/*
 * Memory sectors size
 */
#if defined(TARGET_BYZANCE_YODAG2)
	#define INTMEM_SIZEOF             	(uint32_t)0x00200000 //    2 MiB
	#define INTMEM_SIZEOF_BOOTLOADER	(uint32_t)0x00010000 //   64 KiB
	#define INTMEM_SIZEOF_FIRMWARE		(uint32_t)0x001F0000 // 1984 KiB
#elif defined(TARGET_BYZANCE_YODAG3E)
	#define INTMEM_SIZEOF             	(uint32_t)0x00080000 // 512 KiB
	#define INTMEM_SIZEOF_BOOTLOADER	(uint32_t)0x00010000 //  64 KiB
	#define INTMEM_SIZEOF_FIRMWARE		(uint32_t)0x00070000 // 448 KiB
#elif	defined(TARGET_BYZANCE_WRLSKITG2) || \
		defined(TARGET_BYZANCE_BUSKITG2)
	#define INTMEM_SIZEOF             	(uint32_t)0x00040000 // 256 KiB
	#define INTMEM_SIZEOF_BOOTLOADER	(uint32_t)0x00004000 //  16 KiB
	#define INTMEM_SIZEOF_FIRMWARE    	(uint32_t)0x0001D800 // 118 KiB
	#define INTMEM_SIZEOF_BACKUP      	(uint32_t)0x0001D800 // 118 KiB
	#define INTMEM_SIZEOF_CONFIG      	(uint32_t)0x00001000 //   4 KiB
#endif

/*
 * Memory sectors adresses
 */
typedef enum
{
#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
	INTPART_BOOTLOADER   = (uint32_t)INTMEM_BEGIN,
	INTPART_FIRMWARE     = (uint32_t)INTMEM_BEGIN + INTMEM_SIZEOF_BOOTLOADER,
#elif	defined(TARGET_BYZANCE_WRLSKITG2) || \
		defined(TARGET_BYZANCE_BUSKITG2)
	INTPART_BOOTLOADER   = (uint32_t)INTMEM_BEGIN,
	INTPART_FIRMWARE     = (uint32_t)INTMEM_BEGIN + INTMEM_SIZEOF_BOOTLOADER,
	INTPART_BACKUP       = (uint32_t)INTMEM_BEGIN + INTMEM_SIZEOF_BOOTLOADER + INTMEM_SIZEOF_FIRMWARE,
	INTPART_CONFIG       = (uint32_t)INTMEM_BEGIN + INTMEM_SIZEOF_BOOTLOADER + INTMEM_SIZEOF_FIRMWARE + INTMEM_SIZEOF_BACKUP,
#else 
#error "Target not defined in intmem_config.h"
#endif
} Intpart_t;

/***************************************************************
 ***************************************************************
 * 						CONFIGURATION
 ***************************************************************
 **************************************************************/

#define INTMEM_OFFSET_STRUCT_CONFIGURATION		(uint32_t)0

/***************************************************************
 ***************************************************************
 * 						BINARIES
 ***************************************************************
 **************************************************************/

#define INTMEM_OFFSET_STRUCT_BOOTLOADER			(uint32_t)1024

// 48 bytes reserved for future use

#define INTMEM_OFFSET_STRUCT_FIRMWARE			(uint32_t)1280

// 48 bytes reserved for future use

#define INTMEM_OFFSET_STRUCT_BACKUP				(uint32_t)1536

// 48 bytes reserved for future use

#endif /* INTMEM_CONFIG_H */
