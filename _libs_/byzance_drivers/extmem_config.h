#ifndef EXTMEM_CONFIG_H
#define EXTMEM_CONFIG_H

//TODO: toto asi bude někde externě
typedef enum
{
	EXTPART_YODA_FIRMWARE	= (uint32_t)0x00000000, //0MiB
	EXTPART_BACKUP_FIRMWARE	= (uint32_t)0x00200000, //2MiB
	EXTPART_DEVICE_FIRMWARE	= (uint32_t)0x00400000, //4MiB
	EXTPART_CONFIG			= (uint32_t)0x00600000,	//6MiB
	EXTPART_BOOTLOADER		= (uint32_t)0x007E0000  //8MiB - 128KiB
} Extpart_TypeDef;

/*
Offset a velikost (v bytech) flashFlagu v externí paměti
*/ 
#define EXTMEM_OFFSET_FLASHFLAG     (uint32_t)0
#define EXTMEM_SIZEOF_FLASHFLAG       (uint32_t)4
   
/*
Offset a velikost proměnné (v bytech) normálního firmware
*/ 
#define EXTMEM_OFFSET_MAIN_FIRMWARE_SIZE   (uint32_t)4
#define EXTMEM_SIZEOF_MAIN_FIRMWARE_SIZE   (uint32_t)4

/*
Offset a velikost proměnné (v bytech) záložního firmware
*/ 
#define EXTMEM_OFFSET_BACKUP_FIRMWARE_SIZE   (uint32_t)8
#define EXTMEM_SIZEOF_BACKUP_FIRMWARE_SIZE   (uint32_t)4

/*
Offset a velikost proměnné (v bytech) externího firmware
*/ 
#define EXTMEM_OFFSET_DEVICE_FIRMWARE_SIZE       (uint32_t)12
#define EXTMEM_SIZEOF_DEVICE_FIRMWARE_SIZE       (uint32_t)4

/*
Offset a velikost proměnné (v bytech) normálního firmware
*/ 
#define EXTMEM_OFFSET_MAIN_FIRMWARE_CRC   (uint32_t)16
#define EXTMEM_SIZEOF_MAIN_FIRMWARE_CRC   (uint32_t)4

/*
Offset a velikost proměnné (v bytech) záložního firmware
*/ 
#define EXTMEM_OFFSET_BACKUP_FIRMWARE_CRC   (uint32_t)20
#define EXTMEM_SIZEOF_BACKUP_FIRMWARE_CRC   (uint32_t)4

/*
Offset a velikost proměnné (v bytech) externího firmware
*/ 
#define EXTMEM_OFFSET_DEVICE_FIRMWARE_CRC       (uint32_t)24
#define EXTMEM_SIZEOF_DEVICE_FIRMWARE_CRC       (uint32_t)4

/*
Offset a velikost proměnné (v bytech) IP adresy MQTT serveru
*/ 
#define EXTMEM_OFFSET_MQTT_NORMAL_BROKER_IP        (uint32_t)28
#define EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_IP        (uint32_t)4
                                                                                                                           
/*
Offset a velikost proměnné (v bytech) portu MQTT serveru
*/ 
#define EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PORT        (uint32_t)32
#define EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PORT        (uint32_t)4

/*
Offset a velikost proměnné (v bytech) IP adresy MQTT serveru
*/ 
#define EXTMEM_OFFSET_MQTT_BACKUP_BROKER_IP        (uint32_t)36
#define EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_IP        (uint32_t)4
                                                           
/*
Offset a velikost proměnné (v bytech) portu MQTT serveru
*/ 
#define EXTMEM_OFFSET_MQTT_BACKUP_BROKER_PORT        (uint32_t)40
#define EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_PORT        (uint32_t)4

/*
Offset a velikost (v bytech) autobackup flagu v externí paměti
*/
#define EXTMEM_OFFSET_AUTOBACKUP		(uint32_t)44
#define EXTMEM_SIZEOF_AUTOBACKUP		(uint32_t)4

/*
Offset a velikost (v bytech) aktuální binárky v mikrokontroléru
*/
#define EXTMEM_OFFSET_MCU_FIRMWARE_SIZE		(uint32_t)48
#define EXTMEM_SIZEOF_MCU_FIRMWARE_SIZE		(uint32_t)4

/*
Offset a velikost (v bytech) verze bootloaderu
*/
// BYTE 0 - ASCII ZNAK 'B' (0x42)
// BYTE 1 - BOOTLOADER_VERSION_MAJOR
// BYTE 2 - BOOTLOADER_VERSION_MINOR
// BYTE 3 - BOOTLOADER_VERSION_SUBMINOR
#define EXTMEM_OFFSET_BOOTLOADER_VERSION		(uint32_t)52
#define EXTMEM_SIZEOF_BOOTLOADER_VERSION		(uint32_t)4

/*
Offset a velikost (v bytech) build ID identifikatoru bootloaderu
*/
// build ID je max. 64 bitove pole ASCII znaku ukoncene znakem /0
#define EXTMEM_OFFSET_BOOTLOADER_BUILD_ID		(uint32_t)1000
#define EXTMEM_SIZEOF_BOOTLOADER_BUILD_ID		(uint32_t)64

#endif
