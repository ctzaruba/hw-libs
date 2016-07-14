#ifndef INTMEM_CONFIG_H
#define INTMEM_CONFIG_H

/*
  WRLSKITG2 A BUSKITG2
  oba mají 256KiB paměti
  
  stránka FLASH má 2KiB
  
  64 KiB pro bootloader       (0x10000)
  94 KiB pro device firmware  (0x178000)
  94 KiB pro backup firmware  (0x178000)
  4 KiB pro config            (0x4000)             
*/

typedef enum
{
	INTPART_BOOTLOADER       = (uint32_t)0x08000000, // begin of MCU flash + 0 b
	INTPART_DEVICE_FIRMWARE	 = (uint32_t)0x08010000, // begin of MCU flash + 64 KiB
	INTPART_BACKUP_FIRMWARE	 = (uint32_t)0x08027800, // begin of MCU flash + 64 KiB + 94 KiB
  INTPART_CONFIG            = (uint32_t)0x0803F000,	// begin of MCU flash + 64 KiB + 94 KiB + 94 KiB
} Intmem_TypeDef;
 
/*
Offset a velikost (v bytech) flashFlagu v interní paměti
*/ 
#define INTMEM_OFFSET_FLASHFLAG     (uint32_t)0
#define INTMEM_SIZEOF_FLASHFLAG     (uint32_t)4
   
/*
Offset a velikost proměnné (v bytech) normálního firmware
*/ 
#define INTMEM_OFFSET_MAIN_FIRMWARE_SIZE   (uint32_t)4
#define INTMEM_SIZEOF_MAIN_FIRMWARE_SIZE   (uint32_t)4

/*
Offset a velikost proměnné (v bytech) záložního firmware
*/ 
#define INTMEM_OFFSET_BACKUP_FIRMWARE_SIZE   (uint32_t)8
#define INTMEM_SIZEOF_BACKUP_FIRMWARE_SIZE   (uint32_t)4

/*
Offset a velikost proměnné (v bytech) normálního firmware
*/ 
#define INTMEM_OFFSET_MAIN_FIRMWARE_CRC   (uint32_t)16
#define INTMEM_SIZEOF_MAIN_FIRMWARE_CRC   (uint32_t)4

/*
Offset a velikost proměnné (v bytech) záložního firmware
*/ 
#define INTMEM_OFFSET_BACKUP_FIRMWARE_CRC   (uint32_t)20
#define INTMEM_SIZEOF_BACKUP_FIRMWARE_CRC   (uint32_t)4

/*
Offset a velikost (v bytech) aktuální binárky v mikrokontroléru
*/
#define INTMEM_OFFSET_MCU_FIRMWARE_SIZE		(uint32_t)48
#define INTMEM_SIZEOF_MCU_FIRMWARE_SIZE		(uint32_t)4

/*
Offset a velikost (v bytech) verze bootloaderu
*/
// BYTE 0 - ASCII ZNAK 'B' (0x42)
// BYTE 1 - BOOTLOADER_VERSION_MAJOR
// BYTE 2 - BOOTLOADER_VERSION_MINOR
// BYTE 3 - BOOTLOADER_VERSION_SUBMINOR
#define INTMEM_OFFSET_BOOTLOADER_VERSION		(uint32_t)52
#define INTMEM_SIZEOF_BOOTLOADER_VERSION		(uint32_t)4

/*
Offset a velikost (v bytech) build ID identifikatoru bootloaderu
*/
// build ID je max. 64 bitove pole ASCII znaku ukoncene znakem /0
#define INTMEM_OFFSET_BOOTLOADER_BUILD_ID		(uint32_t)1024
#define INTMEM_SIZEOF_BOOTLOADER_BUILD_ID		(uint32_t)64

#endif
