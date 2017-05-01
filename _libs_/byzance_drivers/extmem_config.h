#ifndef EXTMEM_CONFIG_H
#define EXTMEM_CONFIG_H

/*
 * Memory sectors size
 */
#define EXTMEM_BEGIN              		(uint32_t)0x00000000 // 0 MiB
#define EXTMEM_SIZEOF             		(uint32_t)0x00800000 // 8 MiB

#define EXTMEM_SIZEOF_BUFFER			(uint32_t)0x00200000 // 2 MiB
#define EXTMEM_SIZEOF_BACKUP			(uint32_t)0x00200000 // 2 MiB
#define EXTMEM_SIZEOF_USER				(uint32_t)0x00200000 // 2 MiB
#define EXTMEM_SIZEOF_CONFIG			(uint32_t)0x001FD000 // 2 MiB -
#define EXTMEM_SIZEOF_SECURE_INDEX		(uint32_t)0x00001000 // 4096 bytes
#define EXTMEM_SIZEOF_SECURE_JOURNAL	(uint32_t)0x00002000 // 8192 bytes

/*
 * Memory sectors adresses
 */
typedef enum {
	EXTPART_BUFFER			= (uint32_t)EXTMEM_BEGIN,																		// 0 MiB -> 2 MiB; buffer sector, used for storing binary from Homer
	EXTPART_BACKUP			= (uint32_t)EXTMEM_BEGIN +\
										EXTMEM_SIZEOF_BUFFER, // 2 MiB -> 4 MiB; backup binary
	EXTPART_USER			= (uint32_t)EXTMEM_BEGIN + \
										EXTMEM_SIZEOF_BUFFER + \
										EXTMEM_SIZEOF_BACKUP, // 4 MiB -> 6 MiB; user
	EXTPART_CONFIG			= (uint32_t)EXTMEM_BEGIN + \
										EXTMEM_SIZEOF_BUFFER + \
										EXTMEM_SIZEOF_BACKUP + \
										EXTMEM_SIZEOF_USER,	// 6 MiB -> XX MiB; configuration
	EXTPART_SECURE_INDEX	= (uint32_t)EXTMEM_BEGIN + \
										EXTMEM_SIZEOF_BUFFER + \
										EXTMEM_SIZEOF_BACKUP + \
										EXTMEM_SIZEOF_USER + \
										EXTMEM_SIZEOF_CONFIG,	// XX MiB -> 8 MiB; secure
	EXTPART_SECURE_JOURNAL	= (uint32_t)EXTMEM_BEGIN + \
										EXTMEM_SIZEOF_BUFFER + \
										EXTMEM_SIZEOF_BACKUP + \
										EXTMEM_SIZEOF_USER + \
										EXTMEM_SIZEOF_CONFIG + \
										EXTMEM_SIZEOF_SECURE_INDEX,
} Extpart_t;
                                                      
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

#endif /* EXTMEM_CONFIG_H */
