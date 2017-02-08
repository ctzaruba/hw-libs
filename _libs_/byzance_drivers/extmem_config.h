#ifndef EXTMEM_CONFIG_H
#define EXTMEM_CONFIG_H

typedef enum
{
	EXTPART_BINARY        = (uint32_t)0x00000000,	// 0MiB; binarka, co nahral tyrion
	EXTPART_YODA_BACKUP   = (uint32_t)0x00200000,	// 2MiB; binarka, kterou pouzije yoda jako zalozni
	EXTPART_CONFIG        = (uint32_t)0x00600000	// 6MiB; zacatek konfiguracnich dat
} Extpart_TypeDef;



#define EXTMEM_TOTAL_SIZE			(uint32_t)0x007FFFFF
#define EXTMEM_SPACE_BINARY			(uint32_t)(EXTPART_YODA_BACKUP - EXTPART_BINARY)		// Velikost mista pro binarku
#define EXTMEM_SPACE_BACKUP			(uint32_t)(EXTPART_CONFIG - EXTPART_YODA_BACKUP)		// Velikost mista pro backup binarku

/*
 * Offset a velikost (v bytech) flashFlagu v externí paměti
 *
 * flashflag se nastavi v normalnim programu a indikuje,
 * ze bootloader bude po restartu flashovat a nenabehne do normalniho programu
 */
#define EXTMEM_OFFSET_FLASHFLAG		(uint32_t)0
#define EXTMEM_SIZEOF_FLASHFLAG		(uint32_t)4

/*
 * Offset a velikost (v bytech) autobackup flagu v externí paměti
 *
 * Zapnuty autobackup flag pri behu bootloaderu automaticky
 * pred naflashovanim noveho firmwaru zalohuje aktualni firmware do backup sekce
 */
#define EXTMEM_OFFSET_AUTOBACKUP		(uint32_t)4
#define EXTMEM_SIZEOF_AUTOBACKUP		(uint32_t)4

/*
 * Offset a velikost (v bytech) aktuální binárky v mikrokontroléru
 */
#define EXTMEM_OFFSET_MCU_FIRMWARE_SIZE		(uint32_t)8
#define EXTMEM_SIZEOF_MCU_FIRMWARE_SIZE		(uint32_t)4

/*
 * Offset a velikost (v bytech) verze bootloaderu
 *
 * BYTE 0 - u Yody ASCII znak 'B' (0x42), u device ASCII znak 'b' (0x62)
 * BYTE 1 - BOOTLOADER_VERSION_MAJOR
 * BYTE 2 - BOOTLOADER_VERSION_MINOR
 * BYTE 3 - BOOTLOADER_VERSION_SUBMINOR
 */
#define EXTMEM_OFFSET_BOOTLOADER_VERSION		(uint32_t)12
#define EXTMEM_SIZEOF_BOOTLOADER_VERSION		(uint32_t)4

/*
 Offset a velikost (v bytech) device listu; samotny device list je alokovany od adresy 2048
 */
#define EXTMEM_OFFSET_DEVLIST_COUNTER		(uint32_t)16
#define EXTMEM_SIZEOF_DEVLIST_COUNTER		(uint32_t)4

/*
 Offset a velikost (v bytech) promenne co udrzuje MQTT_DEBUG
 */
#define EXTMEM_OFFSET_MQTT_DEBUG			(uint32_t)20
#define EXTMEM_SIZEOF_MQTT_DEBUG			(uint32_t)4

/*
 Offset a velikost (v bytech) promenne co udrzuje MQTT_DEBUG_LEVEL
 */
#define EXTMEM_OFFSET_MQTT_DEBUG_LEVEL		(uint32_t)24
#define EXTMEM_SIZEOF_MQTT_DEBUG_LEVEL		(uint32_t)4

/*
WIFI SSID length
*/
#define EXTMEM_OFFSET_WIFI_SSID_LENGTH		(uint32_t)28
#define EXTMEM_SIZEOF_WIFI_SSID_LENGTH		(uint32_t)4

/*
WIFI PASSWORD lenthg
*/
#define EXTMEM_OFFSET_WIFI_PASSWORD_LENGTH	(uint32_t)32
#define EXTMEM_SIZEOF_WIFI_PASSWORD_LENGTH	(uint32_t)4

/*
 Offset a velikost (v bytech) promenne co udrzuje bootloader_report
 */
#define EXTMEM_OFFSET_BOOTLOADER_REPORT		(uint32_t)36
#define EXTMEM_SIZEOF_BOOTLOADER_REPORT		(uint32_t)4

/*
 Offset a velikost (v bytech) timestampu, kdy byl bootloader vybuilden
 aktualizuje se pravidelne pri pruchodu bootloaderem, pokud je nejaka zmena
 */
#define EXTMEM_OFFSET_BOOTLOADER_BUILD_TIMESTAMP		(uint32_t)40
#define EXTMEM_SIZEOF_BOOTLOADER_BUILD_TIMESTAMP		(uint32_t)4

/*
 Offset a velikost (v bytech) netsource, tzn. odkud se bude primarne tahat internet
 muze to byt napr. ethernet, nebo wifina
 */
#define EXTMEM_OFFSET_NETSOURCE		(uint32_t)44
#define EXTMEM_SIZEOF_NETSOURCE		(uint32_t)4

/*
 Offset a velikost (v bytech) flagu Configured, ve ktere je ulozeno, jestli je bootloader nakonfigurovan
 0xFF - nenakonfigurovan
 0x00 - nenakonfigurovan
jinak - nakonfigurovan
 */
#define EXTMEM_OFFSET_CONFIGURED		(uint32_t)48
#define EXTMEM_SIZEOF_CONFIGURED		(uint32_t)4

/*
  Offset a velikost (v bytech) flagu Launched
  Bootloader pri flashnuti noveho programu nastavi polozku Launched na true.
  Normalni program pokud zjisti, ze je Launched=true, tak ho vypne na false.
  
  Pokud se program zasekne, watchdog resetuje MCU a bootloader zjistí,
  že Launched nebyl vypnutý -> program nenabehl
  
  Bootloader v takovem pripade spusti obnovu posledniho funkcniho firmware.
 */
#define EXTMEM_OFFSET_LAUNCHED		(uint32_t)52
#define EXTMEM_SIZEOF_LAUNCHED		(uint32_t)4

/*
 *
 *
 *
 * mezi adresou 52+4 a adresou 64 budou volne byty pro budouci vyuziti
 *
 *
 *
 */
   
/*
Offset a velikost proměnné (v bytech) normálního yoda firmware
*/ 
#define EXTMEM_OFFSET_BINARY_SIZE   (uint32_t)64
#define EXTMEM_SIZEOF_BINARY_SIZE   (uint32_t)4

/*
Offset a velikost proměnné (v bytech) CRC normálního yoda firmware
*/ 
#define EXTMEM_OFFSET_BINARY_CRC   (uint32_t)68
#define EXTMEM_SIZEOF_BINARY_CRC   (uint32_t)4

/*
Offset a velikost proměnné (v bytech) normálního yoda firmware
*/ 
#define EXTMEM_OFFSET_YODA_BACKUP_SIZE   (uint32_t)72
#define EXTMEM_SIZEOF_YODA_BACKUP_SIZE   (uint32_t)4

/*
Offset a velikost proměnné (v bytech) CRC normálního yoda firmware
*/ 
#define EXTMEM_OFFSET_YODA_BACKUP_CRC   (uint32_t)76
#define EXTMEM_SIZEOF_YODA_BACKUP_CRC   (uint32_t)4

/*
 *
 *
 *
 * mezi adresou 76+4 a adresou 256 budou volne byty pro budouci vyuziti
 *
 *
 *
 */
                                                                                                                           
/*
Offset a velikost proměnné (v bytech) portu MQTT serveru
*/ 
#define EXTMEM_OFFSET_NORMAL_MQTT_PORT        (uint32_t)256
#define EXTMEM_SIZEOF_NORMAL_MQTT_PORT        (uint32_t)4
                                                           
/*
Offset a velikost proměnné (v bytech) portu MQTT serveru
*/ 
#define EXTMEM_OFFSET_BACKUP_MQTT_PORT        (uint32_t)260
#define EXTMEM_SIZEOF_BACKUP_MQTT_PORT        (uint32_t)4

/*
MAC adresa wifi čipu
*/
#define EXTMEM_OFFSET_WIFI_MAC               (uint32_t)264
#define EXTMEM_SIZEOF_WIFI_MAC               (uint32_t)32

/*
Verze firmware wifi čipu
*/
#define EXTMEM_OFFSET_WIFI_FIRMWARE           (uint32_t)296
#define EXTMEM_SIZEOF_WIFI_FIRMWARE           (uint32_t)4

/*
ID wifi čipu
*/
#define EXTMEM_OFFSET_WIFI_ESPID              (uint32_t)300
#define EXTMEM_SIZEOF_WIFI_ESPID              (uint32_t)4

/*
ID wifi FLASH čipu
*/
#define EXTMEM_OFFSET_WIFI_FLASHID            (uint32_t)304
#define EXTMEM_SIZEOF_WIFI_FLASHID            (uint32_t)4

/*
Velikost wifi flash čipu
*/
#define EXTMEM_OFFSET_WIFI_FLASHSIZE          (uint32_t)308
#define EXTMEM_SIZEOF_WIFI_FLASHSIZE          (uint32_t)4

/*
Rychlost wifi flash čipu
*/
#define EXTMEM_OFFSET_WIFI_FLASHSPEED         (uint32_t)312
#define EXTMEM_SIZEOF_WIFI_FLASHSPEED         (uint32_t)4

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
Offset a velikost (v bytech) build ID identifikatoru bootloaderu
*/
// build ID je max. 63 bytove pole ASCII znaku ukoncene znakem /0 (celkem 64 bytu)
#define EXTMEM_OFFSET_BOOTLOADER_BUILD_ID		(uint32_t)2048
#define EXTMEM_SIZEOF_BOOTLOADER_BUILD_ID		(uint32_t)64

/*
Offset a velikost (v bytech) build ID identifikatoru main firmware
*/
// build ID je max. 63 bytove pole ASCII znaku ukoncene znakem /0 (celkem 64 bytu)
#define EXTMEM_OFFSET_FIRMWARE_BUILD_ID		(uint32_t)2112
#define EXTMEM_SIZEOF_FIRMWARE_BUILD_ID		(uint32_t)64

/*
Offset a velikost (v bytech) build ID identifikatoru backup firmware
*/
// build ID je max. 63 bytove pole ASCII znaku ukoncene znakem /0 (celkem 64 bytu)
#define EXTMEM_OFFSET_BACKUP_BUILD_ID		(uint32_t)2176
#define EXTMEM_SIZEOF_BACKUP_BUILD_ID		(uint32_t)64

/*
 * Offset a velikost (v bytech) verze FIRMWARE
 *
 * BYTE 0 - ASCII CHAR
 * BYTE 1 - FIRMWARE_VERSION_MAJOR
 * BYTE 2 - FIRMWARE_VERSION_MINOR
 * BYTE 3 - FIRMWARE_VERSION_PATCH
 */
#define EXTMEM_OFFSET_FIRMWARE_VERSION		(uint32_t)2240
#define EXTMEM_SIZEOF_FIRMWARE_VERSION		(uint32_t)4

/*
 * Offset a velikost (v bytech) verze BACKUP
 *
 * BYTE 0 - ASCII CHAR
 * BYTE 1 - BACKUP_VERSION_MAJOR
 * BYTE 2 - BACKUP_VERSION_MINOR
 * BYTE 3 - BACKUP_VERSION_PATCH
 */
#define EXTMEM_OFFSET_BACKUP_VERSION		(uint32_t)2244
#define EXTMEM_SIZEOF_BACKUP_VERSION		(uint32_t)4

/*
 * Offset a velikost (v bytech) FIRMWARE build datetime
 *
 */
#define EXTMEM_OFFSET_FIRMWARE_BUILD_TIMESTAMP		(uint32_t)2248
#define EXTMEM_SIZEOF_FIRMWARE_BUILD_TIMESTAMP		(uint32_t)4

/*
 * Offset a velikost (v bytech) verze BACKUP build datetime
 *
 */
#define EXTMEM_OFFSET_BACKUP_BUILD_TIMESTAMP		(uint32_t)2252
#define EXTMEM_SIZEOF_BACKUP_BUILD_TIMESTAMP		(uint32_t)4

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
ALIAS
alias, jakym si pojmenuju svoje zarizeni
*/
#define EXTMEM_OFFSET_ALIAS       				(uint32_t)2208
#define EXTMEM_SIZEOF_ALIAS       				(uint32_t)64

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
