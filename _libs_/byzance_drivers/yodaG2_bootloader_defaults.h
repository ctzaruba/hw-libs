#ifndef YODAG2_BOOTLOADER_DEFAULTS_H
#define YODAG2_BOOTLOADER_DEFAULTS_H

#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)

#include "mbed.h"
#include "extmem.h"
#include "extmem_config.h"
#include "support_functions.h"
#include "yodaG2_bootloader_version.h"

// obecna neinicializovana polozka
#define BOOTLOADER_UNKNOWN_VALUE						0xFFFFFFFF

// default alias = FULL ID

// default broker hostname
#define BOOTLOADER_DEFAULT_MQTT_HOSTNAME				(const char*)"byzance.cz"

// default broker port
#define BOOTLOADER_DEFAULT_MQTT_PORT					(uint32_t)1883

// default broker username
#define BOOTLOADER_DEFAULT_MQTT_USERNAME				(const char*)"user"

// default broker password
#define BOOTLOADER_DEFAULT_MQTT_PASSWORD				(const char*)"pass"

// default wifi ssid
#define BOOTLOADER_DEFAULT_WIFI_SSID					(const char*)"ssid"

// default wifi password
#define BOOTLOADER_DEFAULT_WIFI_PASSWORD				(const char*)"pass"

// default hodnota bootloader reportu
#define BOOTLOADER_DEFAULT_REPORT						1

// default hodnota bootloader autobackupu
#define BOOTLOADER_DEFAULT_AUTOBACKUP					0

// default hodnota netsource
#define BOOTLOADER_DEFAULT_NETSOURCE					1

// default hodnota configured
#define BOOTLOADER_DEFAULT_CONFIGURED					0

#define BOOTLOADER_DEFAULT_WIFI_MAC						'0'
#define BOOTLOADER_DEFAULT_WIFI_FIRMWARE				0
#define BOOTLOADER_DEFAULT_WIFI_ESPID					0
#define BOOTLOADER_DEFAULT_WIFI_FLASHID					0
#define BOOTLOADER_DEFAULT_WIFI_FLASHSIZE				0
#define BOOTLOADER_DEFAULT_WIFI_FLASHSPEED				0

// default hodnota launched flagu
#define BOOTLOADER_DEFAULT_LAUNCHED						0

// default version
#define BOOTLOADER_DEFAULT_BOOTLOADER_VERSION			{'V', 0x00, 0x00, 0x00}
#define BOOTLOADER_DEFAULT_FIRMWARE_VERSION				{'V', 0x00, 0x00, 0x00}
#define BOOTLOADER_DEFAULT_BACKUP_VERSION				{'V', 0x00, 0x00, 0x00}

// default build id
#define BOOTLOADER_DEFAULT_BOOTLOADER_BUILD_ID			0
#define BOOTLOADER_DEFAULT_FIRMWARE_BUILD_ID			0
#define BOOTLOADER_DEFAULT_BACKUP_BUILD_ID				0

// default timestamp
#define BOOTLOADER_DEFAULT_BOOTLOADER_BUILD_TIMESTAMP	0
#define BOOTLOADER_DEFAULT_FIRMWARE_BUILD_TIMESTAMP		0
#define BOOTLOADER_DEFAULT_BACKUP_BUILD_TIMESTAMP		0

void set_defaults(ExtMem *extmem);

#endif /* defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) */

#endif  /*  YODAG2_BOOTLOADER_DEFAUTLS_H */
