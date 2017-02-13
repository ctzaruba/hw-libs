#ifndef YODAG2_BOOTLOADER_DEFAULTS_H
#define YODAG2_BOOTLOADER_DEFAULTS_H

#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)

#include "mbed.h"
#include "extmem.h"
#include "extmem_config.h"
#include "support_functions.h"
#include "yodaG2_bootloader_version.h"
#include "binary_struct.h"
#include "mqtt_struct.h"
#include "yoda_config_struct.h"

// obecna neinicializovana polozka
#define BOOTLOADER_UNKNOWN_VALUE						0xFFFFFFFF

// default alias = FULL ID

// MQTT defaults
#define BOOTLOADER_DEFAULT_MQTT_HOSTNAME				(const char*)"192.168.65.179"
#define BOOTLOADER_DEFAULT_MQTT_PORT					(uint32_t)1881
#define BOOTLOADER_DEFAULT_MQTT_USERNAME				(const char*)"user"
#define BOOTLOADER_DEFAULT_MQTT_PASSWORD				(const char*)"pass"

// default wifi ssid
#define BOOTLOADER_DEFAULT_WIFI_SSID					(const char*)"TARA"

// default wifi password
#define BOOTLOADER_DEFAULT_WIFI_PASSWORD				(const char*)"TaraNet147"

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

// binary defaults
#define BOOTLOADER_DEFAULT_BIN_VERSION_NAME				'V'
#define BOOTLOADER_DEFAULT_BIN_VERSION_MAJOR			0
#define BOOTLOADER_DEFAULT_BIN_VERSION_MINOR			0
#define BOOTLOADER_DEFAULT_BIN_VERSION_PATCH			0
#define BOOTLOADER_DEFAULT_BIN_SIZE						0
#define BOOTLOADER_DEFAULT_BIN_CRC						0
#define BOOTLOADER_DEFAULT_BIN_TIMESTAMP				0
#define BOOTLOADER_DEFAULT_BIN_BUILD_ID					'0'
#define BOOTLOADER_DEFAULT_BIN_NAME						'0'

void set_defaults(ExtMem *extmem);
bool clear_binary_info(ExtMem *extmem, uint32_t address);
bool clear_mqtt_info(ExtMem *extmem, uint32_t address);
bool clear_config(ExtMem *extmem, uint32_t address);

#endif /* defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) */

#endif  /*  YODAG2_BOOTLOADER_DEFAUTLS_H */
