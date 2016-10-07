#ifndef INTMEM_CONFIG_H
#define INTMEM_CONFIG_H

/*
  WRLSKITG2 A BUSKITG2
  oba mají 256KiB paměti
  
  stránka FLASH má 2KiB
  
  16 KiB pro bootloader        (0x10000)
  118 KiB pro device firmware  (0x1D800)
  118 KiB pro backup firmware  (0x1D800)
  4 KiB pro config            (0x1000)             
*/

typedef enum
{
#if defined(TARGET_BYZANCE_YODAG2)
	INTPART_BOOTLOADER		= (uint32_t)0x08000000, // begin of MCU flash + 0 b
	INTPART_YODA_FIRMWARE	= (uint32_t)0x08010000, // begin of MCU flash + 64 KiB
#elif defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	INTPART_BOOTLOADER		= (uint32_t)0x08000000, // begin of MCU flash + 0 b
	INTPART_DEVICE_FIRMWARE	= (uint32_t)0x08004000, // begin of MCU flash + 16 KiB; odsud bezi normalni firmare pro device
	INTPART_BACKUP_FIRMWARE	= (uint32_t)0x08021800, // begin of MCU flash + 16 KiB + 118 KiB; novy firmware se zapisuje do backup
	INTPART_CONFIG			= (uint32_t)0x0803F000,	// begin of MCU flash + 16 KiB + 118 KiB + 118 KiB
#else
#error "Target not defined in intmem_config.h"
#endif
} Intmem_TypeDef;
 
/*
Offset a velikost (v bytech) flashFlagu v interní paměti
*/ 
#define INTMEM_OFFSET_FLASHFLAG     (uint32_t)0
#define INTMEM_SIZEOF_FLASHFLAG     (uint32_t)4
   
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
