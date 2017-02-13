#ifndef EXTMEM_CONFIG_H
#define EXTMEM_CONFIG_H

typedef enum
{
	EXTPART_BUFFER        = (uint32_t)0x00000000,	// 0MiB; binarka, co nahral homer
	EXTPART_YODA_BACKUP   = (uint32_t)0x00200000,	// 2MiB; binarka, kterou pouzije yoda jako zalozni
	EXTPART_CONFIG        = (uint32_t)0x00600000	// 6MiB; zacatek konfiguracnich dat
} Extpart_t;

/*
 * Memory allocation
 */
#define EXTMEM_TOTAL_SIZE			(uint32_t)0x007FFFFF
#define EXTMEM_SPACE_BUFFER			(uint32_t)(EXTPART_YODA_BACKUP - EXTPART_BUFFER)		// Velikost mista pro binarku
#define EXTMEM_SPACE_BACKUP			(uint32_t)(EXTPART_CONFIG - EXTPART_YODA_BACKUP)		// Velikost mista pro backup binarku


/*
 * SIZE macros
 */
#define SIZEOF_INTEGER			4
#define SIZEOF_WIFI_SSID		32
#define SIZEOF_WIFI_PASSWORD	64
#define SIZEOF_MAC				32
#define SIZEOF_ALIAS			64

/***************************************************************
 ***************************************************************
 * 						CONFIGURATION
 ***************************************************************
 **************************************************************/

#define EXTMEM_OFFSET_STRUCT_CONFIGURATION		(uint32_t)0

/***************************************************************
 ***************************************************************
 * 						WIFI CREDENTIALS
 ***************************************************************
 **************************************************************/

#define EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS	(uint32_t)128

// todo: sizeof

/***************************************************************
 ***************************************************************
 * 						WIFI MODULE
 ***************************************************************
 **************************************************************/

#define EXTMEM_OFFSET_STRUCT_WIFI_MODULE		(uint32_t)256

// todo: sizeof

/***************************************************************
 ***************************************************************
 * 						MQTT
 ***************************************************************
 **************************************************************/

#define EXTMEM_OFFSET_STRUCT_MQTT_NORMAL		(uint32_t)512

// 60 bytes reserved for future use

#define EXTMEM_OFFSET_STRUCT_MQTT_BACKUP		(uint32_t)768

// 60 bytes reserved for future use

/***************************************************************
 ***************************************************************
 * 						BINARIES
 ***************************************************************
 **************************************************************/

#define EXTMEM_OFFSET_STRUCT_BOOTLOADER			(uint32_t)1024

// 48 bytes reserved for future use

#define EXTMEM_OFFSET_STRUCT_FIRMWARE			(uint32_t)1280

// 48 bytes reserved for future use

#define EXTMEM_OFFSET_STRUCT_BACKUP				(uint32_t)1536

// 48 bytes reserved for future use

#define EXTMEM_OFFSET_STRUCT_BUFFER				(uint32_t)1792

// 48 bytes reserved for future use

/***************************************************************
 ***************************************************************
 * 						DEVLIST
 ***************************************************************
 **************************************************************/

/*
 Offset a velikost (v bytech) device listu; samotny device list je alokovany od adresy 2048
 */
#define EXTMEM_OFFSET_DEVLIST_COUNTER		(uint32_t)2048
#define EXTMEM_SIZEOF_DEVLIST_COUNTER		(uint32_t)4

/*
 Offset a maximalni velikost (v bytech) device listu
 */
#define EXTMEM_OFFSET_DEVLIST_PLACE		(uint32_t)4096
#define EXTMEM_SIZEOF_DEVLIST_PLACE		(uint32_t)4096

#endif
