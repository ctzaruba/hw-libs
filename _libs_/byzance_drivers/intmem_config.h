#ifndef INTMEM_CONFIG_H
#define INTMEM_CONFIG_H

#if !defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)&&!defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER)&&!defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
	#include "mbed.h"
#endif

#define INTMEM_BEGIN              	(uint32_t)0x08000000 //   0 MiB

/*
 * Memory sectors size
 */
#if defined(TARGET_BYZANCE_YODAG2)
#define INTMEM_SIZEOF             	(uint32_t)0x00080000 // 512 KiB
#define INTMEM_SIZEOF_BOOTLOADER	(uint32_t)0x00010000 //  64 KiB
#define INTMEM_SIZEOF_FIRMWARE		(uint32_t)0x00070000 // 448 KiB
#elif defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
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
#if defined(TARGET_BYZANCE_YODAG2)
	INTPART_BOOTLOADER   = (uint32_t)INTMEM_BEGIN,
	INTPART_FIRMWARE     = (uint32_t)INTMEM_BEGIN + INTMEM_SIZEOF_BOOTLOADER,
#elif defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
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
 
/*
Offset a velikost (v bytech) flashFlagu v interní paměti
*/ 
#define INTMEM_OFFSET_FLASHFLAG     (uint32_t)0
#define INTMEM_SIZEOF_FLASHFLAG     (uint32_t)4
   
// compatibility
//#define BULLSHIT
#ifdef BULLSHIT   
/*
Offset a velikost proměnné (v bytech) normálního firmware
*/ 
#define INTMEM_OFFSET_ACTUAL_FIRMWARE_SIZE   (uint32_t)4
#define INTMEM_SIZEOF_ACTUAL_FIRMWARE_SIZE   (uint32_t)4

/*
Offset a velikost proměnné (v bytech) záložního firmware
*/ 
#define INTMEM_OFFSET_NEW_FIRMWARE_SIZE   (uint32_t)8
#define INTMEM_SIZEOF_NEW_FIRMWARE_SIZE   (uint32_t)4

/*
Offset a velikost proměnné (v bytech) normálního firmware
*/ 
#define INTMEM_OFFSET_ACTUAL_FIRMWARE_CRC   (uint32_t)16
#define INTMEM_SIZEOF_ACTUAL_FIRMWARE_CRC   (uint32_t)4

/*
Offset a velikost proměnné (v bytech) záložního firmware
*/ 
#define INTMEM_OFFSET_NEW_FIRMWARE_CRC   (uint32_t)20
#define INTMEM_SIZEOF_NEW_FIRMWARE_CRC   (uint32_t)4


/*
Offset a velikost proměnné (v bytech) záložního firmware - typ firmware
*/
#define INTMEM_OFFSET_NEW_FIRMWARE_TYPE   (uint32_t)24
#define INTMEM_SIZEOF_NEW_FIRMWARE_TYPE   (uint32_t)4
/*
 *
 *
 *
 * mezi adresou 20+4 a adresou 64 budou volne byty pro budouci vyuziti
 *
 *
 *
 */

/*
Offset a velikost (v bytech) verze bootloaderu
*/
// BYTE 0 - ASCII ZNAK 'b' (0x62) // YODA má velké 'B', device má malé 'b'
// BYTE 1 - BOOTLOADER_VERSION_MAJOR
// BYTE 2 - BOOTLOADER_VERSION_MINOR
// BYTE 3 - BOOTLOADER_VERSION_SUBMINOR
#define INTMEM_OFFSET_BOOTLOADER_VERSION		(uint32_t)64
#define INTMEM_SIZEOF_BOOTLOADER_VERSION		(uint32_t)4

/*
 Offset a velikost (v bytech) timestampu, kdy byl bootloader vybuilden
 aktualizuje se pravidelne pri pruchodu bootloaderem, pokud je nejaka zmena
 */
#define INTMEM_OFFSET_BOOTLOADER_BUILD_TIMESTAMP		(uint32_t)68
#define INTMEM_SIZEOF_BOOTLOADER_BUILD_TIMESTAMP		(uint32_t)4

/*
 *
 *
 *
 * mezi adresou 68+4 a adresou 128 budou volne byty pro budouci vyuziti
 *
 *
 *
 */

/*
Offset a velikost (v bytech) build ID identifikatoru bootloaderu
*/
// build ID je max. 64 bitove pole ASCII znaku ukoncene znakem /0
#define INTMEM_OFFSET_BOOTLOADER_BUILD_ID		(uint32_t)128
#define INTMEM_SIZEOF_BOOTLOADER_BUILD_ID		(uint32_t)64
#endif

#endif
