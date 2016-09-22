#ifndef EXTMEM_CONFIG_H
#define EXTMEM_CONFIG_H

typedef enum
{
	EXTPART_YODA_FIRMWARE	= (uint32_t)0x00000000, //0MiB
	EXTPART_BACKUP_FIRMWARE	= (uint32_t)0x00200000, //2MiB
	EXTPART_DEVICE_FIRMWARE	= (uint32_t)0x00400000, //4MiB
	EXTPART_CONFIG			= (uint32_t)0x00600000,	//6MiB
	EXTPART_BOOTLOADER		= (uint32_t)0x007E0000  //8MiB - 128KiB
} Extpart_TypeDef;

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
 *
 * (nemusi byt shodna s YODA_FIRMWARE ani YODA_BACKUP)
 * nastavuje se v bootloaderu, pokud bootloader do MCU nahraje nejakou binarku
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
 *
 *
 *
 * mezi adresou 40+4 a adresou 64 budou volne byty pro budouci vyuziti
 *
 *
 *
 */
   
/*
Offset a velikost proměnné (v bytech) normálního yoda firmware
*/ 
#define EXTMEM_OFFSET_YODA_FIRMWARE_SIZE   (uint32_t)64
#define EXTMEM_SIZEOF_YODA_FIRMWARE_SIZE   (uint32_t)4

/*
Offset a velikost proměnné (v bytech) záložního yoda firmware
*/ 
#define EXTMEM_OFFSET_YODA_BACKUP_SIZE   (uint32_t)68
#define EXTMEM_SIZEOF_YODA_BACKUP_SIZE   (uint32_t)4

/*
Offset a velikost proměnné (v bytech) yoda bootloaderu
*/ 
#define EXTMEM_OFFSET_YODA_BOOTLOADER_SIZE       (uint32_t)72
#define EXTMEM_SIZEOF_YODA_BOOTLOADER_SIZE       (uint32_t)4

/*
Offset a velikost proměnné (v bytech) device firmware
*/
#define EXTMEM_OFFSET_DEVICE_FIRMWARE_SIZE       (uint32_t)76
#define EXTMEM_SIZEOF_DEVICE_FIRMWARE_SIZE       (uint32_t)4

/*
Offset a velikost proměnné (v bytech) device bootloaderu
*/
#define EXTMEM_OFFSET_DEVICE_BOOTLOADER_SIZE       (uint32_t)80
#define EXTMEM_SIZEOF_DEVICE_BOOTLOADER_SIZE       (uint32_t)4

/*
 *
 *
 *
 * mezi adresou 80+4 a adresou 128 budou volne byty pro budouci vyuziti
 *
 *
 *
 */

/*
Offset a velikost proměnné (v bytech) CRC normálního yoda firmware
*/ 
#define EXTMEM_OFFSET_YODA_FIRMWARE_CRC   (uint32_t)128
#define EXTMEM_SIZEOF_YODA_FIRMWARE_CRC   (uint32_t)4

/*
Offset a velikost proměnné (v bytech) CRC záložního yoda firmware
*/ 
#define EXTMEM_OFFSET_YODA_BACKUP_CRC   (uint32_t)132
#define EXTMEM_SIZEOF_YODA_BACKUP_CRC   (uint32_t)4

/*
Offset a velikost proměnné (v bytech) CRC normálního yoda bootloaderu
*/
#define EXTMEM_OFFSET_YODA_BOOTLOADER_CRC   (uint32_t)136
#define EXTMEM_SIZEOF_YODA_BOOTLOADER_CRC   (uint32_t)4

/*
Offset a velikost proměnné (v bytech) CRC device firmware
*/ 
#define EXTMEM_OFFSET_DEVICE_FIRMWARE_CRC       (uint32_t)140
#define EXTMEM_SIZEOF_DEVICE_FIRMWARE_CRC       (uint32_t)4

/*
Offset a velikost proměnné (v bytech) CRC device bootloaderu
*/
#define EXTMEM_OFFSET_DEVICE_BOOTLOADER_CRC       (uint32_t)144
#define EXTMEM_SIZEOF_DEVICE_BOOTLOADER_CRC       (uint32_t)4

/*
 *
 *
 *
 * mezi adresou 144+4 a adresou 256 budou volne byty pro budouci vyuziti
 *
 *
 *
 */
                                                                                                                           
/*
Offset a velikost proměnné (v bytech) portu MQTT serveru
*/ 
#define EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PORT        (uint32_t)256
#define EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PORT        (uint32_t)4
                                                           
/*
Offset a velikost proměnné (v bytech) portu MQTT serveru
*/ 
#define EXTMEM_OFFSET_MQTT_BACKUP_BROKER_PORT        (uint32_t)260
#define EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_PORT        (uint32_t)4

/*
 *
 *
 *
 * mezi adresou 268+4 a adresou 512 budou volne byty pro budouci vyuziti
 *
 *
 *
 */

/*
 * Offset a velikost (v bytech) uzivatelskeho jmena pro normalni MQTT broker
 *
 */
#define EXTMEM_OFFSET_MQTT_NORMAL_BROKER_USERNAME	(uint32_t)514
#define EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_USERNAME	(uint32_t)64

/*
 * Offset a velikost (v bytech) hesla pro normalni MQTT broker
 *
 */
#define EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PASSWORD	(uint32_t)578
#define EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PASSWORD	(uint32_t)64

/*
 * Offset a velikost (v bytech) uzivatelskeho jmena pro zalozni MQTT broker
 *
 */
#define EXTMEM_OFFSET_MQTT_BACKUP_BROKER_USERNAME	(uint32_t)642
#define EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_USERNAME	(uint32_t)64

/*
 * Offset a velikost (v bytech) hesla pro zalozni MQTT broker
 *
 */
#define EXTMEM_OFFSET_MQTT_BACKUP_BROKER_PASSWORD	(uint32_t)706
#define EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_PASSWORD	(uint32_t)64

/*
 * Offset a velikost (v bytech) uzivatelskeho jmena pro zalozni MQTT broker
 *
 */
#define EXTMEM_OFFSET_MQTT_NORMAL_BROKER_HOSTNAME	(uint32_t)770
#define EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_HOSTNAME	(uint32_t)256

/*
 * Offset a velikost (v bytech) hesla pro zalozni MQTT broker
 *
 */
#define EXTMEM_OFFSET_MQTT_BACKUP_BROKER_HOSTNAME	(uint32_t)1026
#define EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_HOSTNAME	(uint32_t)256

/*
 *
 *
 *
 * mezi adresou 1026+256 a adresou 2048 budou volne byty pro budouci vyuziti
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
WIFI SSID
melo by to byt do 32 znaku, zatim radsi pouzijeme 128
*/
#define EXTMEM_OFFSET_WIFI_SSID					(uint32_t)2112
#define EXTMEM_SIZEOF_WIFI_SSID					(uint32_t)128

/*
WIFI USERNAME
melo by to byt do 64 znaku, zatim radsi pouzijeme 128
*/
#define EXTMEM_OFFSET_WIFI_USERNAME				(uint32_t)2240
#define EXTMEM_SIZEOF_WIFI_USERNAME				(uint32_t)128

/*
WIFI PASSWORD
melo by to byt do 64 znaku, zatim radsi pouzijeme 128
*/
#define EXTMEM_OFFSET_WIFI_PASSWORD				(uint32_t)2368
#define EXTMEM_SIZEOF_WIFI_PASSWORD				(uint32_t)128

/*
 *
 *
 *
 * mezi adresou 2368+128 a adresou 4096 budou volne byty pro budouci vyuziti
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
