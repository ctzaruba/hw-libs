#ifndef YODAG2_BOOTLOADER_DEFAULTS_H
#define YODAG2_BOOTLOADER_DEFAULTS_H

#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)

#include "mbed.h"
#include "extmem.h"
#include "extmem_config.h"
#include "support_functions.h"
#include "yodaG2_bootloader_version.h"
#include "struct_binary.h"
#include "struct_mqtt.h"
#include "struct_yoda_config.h"
#include "struct_wifi_credentials.h"
#include "struct_wifi_module.h"

// obecna neinicializovana polozka
#define BOOTLOADER_UNKNOWN_VALUE						0xFFFFFFFF

// default alias = FULL ID

// MQTT defaults
#define BOOTLOADER_DEFAULT_MQTT_HOSTNAME				(const char*)"192.168.65.179"
#define BOOTLOADER_DEFAULT_MQTT_PORT					(uint32_t)1881
#define BOOTLOADER_DEFAULT_MQTT_USERNAME				(const char*)"user"
#define BOOTLOADER_DEFAULT_MQTT_PASSWORD				(const char*)"pass"

#define BOOTLOADER_DEFAULT_DEVLIST_COUNTER				0

// configuration
#define BOOTLOADER_DEFAULT_CONF_FLASHFLAG				0
#define BOOTLOADER_DEFAULT_CONF_AUTOBACKUP				0
#define BOOTLOADER_DEFAULT_CONF_MQTT_DEBUG				0
#define BOOTLOADER_DEFAULT_CONF_MQTT_DEBUG_LEVEL		0
#define BOOTLOADER_DEFAULT_CONF_BOOTLOADER_REPORT		1
#define BOOTLOADER_DEFAULT_CONF_NETSOURCE				1
#define BOOTLOADER_DEFAULT_CONF_CONFIGURED				0
#define BOOTLOADER_DEFAULT_CONF_LAUNCHED				0
#define BOOTLOADER_DEFAULT_CONF_ALIAS					"DEFAULT"

#define BOOTLOADER_DEFAULT_WIFI_VERSION_NAME			'V'
#define BOOTLOADER_DEFAULT_WIFI_VERSION_MAJOR			0
#define BOOTLOADER_DEFAULT_WIFI_VERSION_MINOR			0
#define BOOTLOADER_DEFAULT_WIFI_VERSION_PATCH			0
#define BOOTLOADER_DEFAULT_WIFI_MAC						(const char*)"00:00:00:00:00:00"
#define BOOTLOADER_DEFAULT_WIFI_ESPID					0
#define BOOTLOADER_DEFAULT_WIFI_FLASHID					0
#define BOOTLOADER_DEFAULT_WIFI_FLASHSIZE				0
#define BOOTLOADER_DEFAULT_WIFI_FLASHSPEED				0

// default wifi credentials
#define BOOTLOADER_DEFAULT_WIFI_CRED_SSID				(const char*)"TARA"
#define BOOTLOADER_DEFAULT_WIFI_CRED_PASSWORD			(const char*)"TaraNet147"

// binary defaults
#define BOOTLOADER_DEFAULT_BIN_VERSION_NAME				'V'
#define BOOTLOADER_DEFAULT_BIN_VERSION_MAJOR			0
#define BOOTLOADER_DEFAULT_BIN_VERSION_MINOR			0
#define BOOTLOADER_DEFAULT_BIN_VERSION_PATCH			0
#define BOOTLOADER_DEFAULT_BIN_SIZE						0
#define BOOTLOADER_DEFAULT_BIN_CRC						0
#define BOOTLOADER_DEFAULT_BIN_TIMESTAMP				0
#define BOOTLOADER_DEFAULT_BIN_BUILD_ID					"DEFAULT"
#define BOOTLOADER_DEFAULT_BIN_NAME						"DEFAULT"

typedef enum : unsigned char {
	DEFAULTS_OK				= 0x00, // vše ok
	DEFAULTS_CHANGED		= 0x01,
	DEFAULTS_ERROR			= 0xFF
} Defaults_t;

void set_defaults(ExtMem *extmem, char* prefix, Serial &serial);

Defaults_t clear_binary_info(ExtMem *extmem, uint32_t address);
Defaults_t clear_mqtt_info(ExtMem *extmem, uint32_t address);
Defaults_t clear_config(ExtMem *extmem, uint32_t address);
Defaults_t clear_wifi_info(ExtMem *extmem, uint32_t address);
Defaults_t clear_wifi_credentials(ExtMem *extmem, uint32_t address);

#endif /* defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) */

#endif  /*  YODAG2_BOOTLOADER_DEFAUTLS_H */
