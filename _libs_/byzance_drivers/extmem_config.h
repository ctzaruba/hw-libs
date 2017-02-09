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

#define SIZEOF_MQTT_USERNAME	64
#define SIZEOF_MQTT_PASSWORD	64
#define SIZEOF_MQTT_HOSTNAME	128

#define SIZEOF_ALIAS			64

#define SIZEOF_BINARY_STRUCT	144

/***************************************************************
 ***************************************************************
 * 						FLAGS
 ***************************************************************
 **************************************************************/

/*
 * Offset a velikost (v bytech) flashFlagu v externí paměti
 *
 * flashflag se nastavi v normalnim programu a indikuje,
 * ze bootloader bude po restartu flashovat a nenabehne do normalniho programu
 */
#define EXTMEM_OFFSET_FLASHFLAG				(uint32_t)0
#define EXTMEM_SIZEOF_FLASHFLAG				(uint32_t)SIZEOF_INTEGER

/*
 * Offset a velikost (v bytech) autobackup flagu v externí paměti
 *
 * Zapnuty autobackup flag pri behu bootloaderu automaticky
 * pred naflashovanim noveho firmwaru zalohuje aktualni firmware do backup sekce
 */
#define EXTMEM_OFFSET_AUTOBACKUP			(uint32_t)4
#define EXTMEM_SIZEOF_AUTOBACKUP			(uint32_t)SIZEOF_INTEGER

/*
 Offset a velikost (v bytech) device listu; samotny device list je alokovany od adresy 2048
 */
#define EXTMEM_OFFSET_DEVLIST_COUNTER		(uint32_t)8
#define EXTMEM_SIZEOF_DEVLIST_COUNTER		(uint32_t)SIZEOF_INTEGER

/*
 * Offset a velikost (v bytech) promenne co udrzuje MQTT_DEBUG
 */
#define EXTMEM_OFFSET_MQTT_DEBUG			(uint32_t)12
#define EXTMEM_SIZEOF_MQTT_DEBUG			(uint32_t)SIZEOF_INTEGER

/*
 * Offset a velikost (v bytech) promenne co udrzuje MQTT_DEBUG_LEVEL
 */
#define EXTMEM_OFFSET_MQTT_DEBUG_LEVEL		(uint32_t)16
#define EXTMEM_SIZEOF_MQTT_DEBUG_LEVEL		(uint32_t)SIZEOF_INTEGER

/*
 * WIFI SSID length
 */
#define EXTMEM_OFFSET_WIFI_SSID_LENGTH		(uint32_t)20
#define EXTMEM_SIZEOF_WIFI_SSID_LENGTH		(uint32_t)SIZEOF_INTEGER

/*
 * WIFI PASSWORD length
 */
#define EXTMEM_OFFSET_WIFI_PASSWORD_LENGTH	(uint32_t)24
#define EXTMEM_SIZEOF_WIFI_PASSWORD_LENGTH	(uint32_t)SIZEOF_INTEGER

/*
 * Offset a velikost (v bytech) promenne co udrzuje bootloader_report
 */
#define EXTMEM_OFFSET_BOOTLOADER_REPORT		(uint32_t)28
#define EXTMEM_SIZEOF_BOOTLOADER_REPORT		(uint32_t)SIZEOF_INTEGER

/*
 * Offset a velikost (v bytech) netsource, tzn. odkud se bude primarne tahat internet
 * 1 - Ethernet
 * 2 - Wifi
 */
#define EXTMEM_OFFSET_NETSOURCE				(uint32_t)32
#define EXTMEM_SIZEOF_NETSOURCE				(uint32_t)SIZEOF_INTEGER

/*
 * Offset a velikost (v bytech) flagu Configured, ve ktere je ulozeno, jestli je bootloader nakonfigurovan
 * 0xFF - nenakonfigurovan
 * 0x00 - nenakonfigurovan
 * jinak - nakonfigurovan
 */
#define EXTMEM_OFFSET_CONFIGURED			(uint32_t)36
#define EXTMEM_SIZEOF_CONFIGURED			(uint32_t)SIZEOF_INTEGER

/*
  Offset a velikost (v bytech) flagu Launched
  Bootloader pri flashnuti noveho programu nastavi polozku Launched na true.
  Normalni program pokud zjisti, ze je Launched=true, tak ho vypne na false.
  
  Pokud se program zasekne, watchdog resetuje MCU a bootloader zjistí,
  že Launched nebyl vypnutý -> program nenabehl
  
  Bootloader v takovem pripade spusti obnovu posledniho funkcniho firmware.
 */
#define EXTMEM_OFFSET_LAUNCHED				(uint32_t)40
#define EXTMEM_SIZEOF_LAUNCHED				(uint32_t)SIZEOF_INTEGER

// 20 bytes reserved for future use

/*
 * ALIAS
 * device alias in human readable format
 */
#define EXTMEM_OFFSET_ALIAS       				(uint32_t)64
#define EXTMEM_SIZEOF_ALIAS       				(uint32_t)SIZEOF_ALIAS

/***************************************************************
 ***************************************************************
 * 						BINARIES
 ***************************************************************
 **************************************************************/

#define EXTMEM_OFFSET_BOOTLOADER_STRUCT_PLACE	(uint32_t)1024
#define EXTMEM_SIZEOF_BOOTLOADER_STRUCT_PLACE	(uint32_t)SIZEOF_BINARY_STRUCT

// 48 bytes reserved for future use

#define EXTMEM_OFFSET_FIRMWARE_STRUCT_PLACE		(uint32_t)1280
#define EXTMEM_SIZEOF_FIRMWARE_STRUCT_PLACE		(uint32_t)SIZEOF_BINARY_STRUCT

// 48 bytes reserved for future use

#define EXTMEM_OFFSET_BACKUP_STRUCT_PLACE		(uint32_t)1536
#define EXTMEM_SIZEOF_BACKUP_STRUCT_PLACE		(uint32_t)SIZEOF_BINARY_STRUCT

// 48 bytes reserved for future use

#define EXTMEM_OFFSET_BUFFER_STRUCT_PLACE		(uint32_t)1792
#define EXTMEM_SIZEOF_BUFFER_STRUCT_PLACE		(uint32_t)SIZEOF_BINARY_STRUCT

// 48 bytes reserved for future use

/***************************************************************
 ***************************************************************
 * 						MQTT
 ***************************************************************
 **************************************************************/
                                                                                                                           
/*
Offset a velikost proměnné (v bytech) portu MQTT serveru
*/ 
#define EXTMEM_OFFSET_NORMAL_MQTT_PORT        (uint32_t)256
#define EXTMEM_SIZEOF_NORMAL_MQTT_PORT        (uint32_t)SIZEOF_INTEGER
                                                           
/*
Offset a velikost proměnné (v bytech) portu MQTT serveru
*/ 
#define EXTMEM_OFFSET_BACKUP_MQTT_PORT        (uint32_t)260
#define EXTMEM_SIZEOF_BACKUP_MQTT_PORT        (uint32_t)SIZEOF_INTEGER

/***************************************************************
 ***************************************************************
 * 						WIFI
 ***************************************************************
 **************************************************************/
/*
MAC adresa wifi čipu
*/
#define EXTMEM_OFFSET_WIFI_MAC               (uint32_t)264
#define EXTMEM_SIZEOF_WIFI_MAC               (uint32_t)32

/*
Verze firmware wifi čipu
*/
#define EXTMEM_OFFSET_WIFI_FIRMWARE           (uint32_t)296
#define EXTMEM_SIZEOF_WIFI_FIRMWARE           (uint32_t)SIZEOF_INTEGER

/*
ID wifi čipu
*/
#define EXTMEM_OFFSET_WIFI_ESPID              (uint32_t)300
#define EXTMEM_SIZEOF_WIFI_ESPID              (uint32_t)SIZEOF_INTEGER

/*
ID wifi FLASH čipu
*/
#define EXTMEM_OFFSET_WIFI_FLASHID            (uint32_t)304
#define EXTMEM_SIZEOF_WIFI_FLASHID            (uint32_t)SIZEOF_INTEGER

/*
Velikost wifi flash čipu
*/
#define EXTMEM_OFFSET_WIFI_FLASHSIZE          (uint32_t)308
#define EXTMEM_SIZEOF_WIFI_FLASHSIZE          (uint32_t)SIZEOF_INTEGER

/*
Rychlost wifi flash čipu
*/
#define EXTMEM_OFFSET_WIFI_FLASHSPEED         (uint32_t)312
#define EXTMEM_SIZEOF_WIFI_FLASHSPEED         (uint32_t)SIZEOF_INTEGER

/*
 *
 *
 *
 * mezi adresou 312+4 a adresou 512 budou volne byty pro budouci vyuziti
 *
 *
 *
 */

/*
 * Offset a velikost (v bytech) uzivatelskeho jmena pro normalni MQTT broker
 *
 */
#define EXTMEM_OFFSET_NORMAL_MQTT_USERNAME	(uint32_t)514
#define EXTMEM_SIZEOF_NORMAL_MQTT_USERNAME	(uint32_t)64

/*
 * Offset a velikost (v bytech) hesla pro normalni MQTT broker
 *
 */
#define EXTMEM_OFFSET_NORMAL_MQTT_PASSWORD	(uint32_t)578
#define EXTMEM_SIZEOF_NORMAL_MQTT_PASSWORD	(uint32_t)64

/*
 * Offset a velikost (v bytech) uzivatelskeho jmena pro zalozni MQTT broker
 *
 */
#define EXTMEM_OFFSET_BACKUP_MQTT_USERNAME	(uint32_t)642
#define EXTMEM_SIZEOF_BACKUP_MQTT_USERNAME	(uint32_t)64

/*
 * Offset a velikost (v bytech) hesla pro zalozni MQTT broker
 *
 */
#define EXTMEM_OFFSET_BACKUP_MQTT_PASSWORD	(uint32_t)706
#define EXTMEM_SIZEOF_BACKUP_MQTT_PASSWORD	(uint32_t)64

/*
 * Offset a velikost (v bytech) uzivatelskeho jmena pro zalozni MQTT broker
 *
 */
#define EXTMEM_OFFSET_NORMAL_MQTT_HOSTNAME	(uint32_t)770
#define EXTMEM_SIZEOF_NORMAL_MQTT_HOSTNAME	(uint32_t)128

/*
 * Offset a velikost (v bytech) hesla pro zalozni MQTT broker
 *
 */
#define EXTMEM_OFFSET_BACKUP_MQTT_HOSTNAME	(uint32_t)898
#define EXTMEM_SIZEOF_BACKUP_MQTT_HOSTNAME	(uint32_t)128

/*
 *
 *
 *
 * mezi adresou 898+128 a adresou 2048 budou volne byty pro budouci vyuziti
 *
 *
 *
 */

/*
WIFI SSID
melo by to byt do 32 znaku, podle standardu pouze ASCII
*/
#define EXTMEM_OFFSET_WIFI_SSID					(uint32_t)2112
#define EXTMEM_SIZEOF_WIFI_SSID					(uint32_t)32

/*
WIFI PASSWORD
melo by to byt do 64 znaku
*/
#define EXTMEM_OFFSET_WIFI_PASSWORD				(uint32_t)2144
#define EXTMEM_SIZEOF_WIFI_PASSWORD				(uint32_t)64


/*
 *
 *
 *
 * mezi adresou 2208+64 a adresou 4096 budou volne byty pro budouci vyuziti
 *
 *
 *
 */

/*
 Offset a maximalni velikost (v bytech) device listu
 */
#define EXTMEM_OFFSET_DEVLIST_PLACE		(uint32_t)4096
#define EXTMEM_SIZEOF_DEVLIST_PLACE		(uint32_t)4096

#endif
