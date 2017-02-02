#ifndef YODAG2_BOOTLOADER_DEFAULTS_H
#define YODAG2_BOOTLOADER_DEFAULTS_H

#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)

#include "mbed.h"
#include "extmem.h"
#include "extmem_config.h"
#include "support_functions.h"
#include "yodaG2_bootloader_version.h"

// obecna neinicializovana polozka
#define BOOTLOADER_UNKNOWN_VALUE					0xFFFFFFFF

// default alias = FULL ID

// default broker hostname
#define BOOTLOADER_DEFAULT_MQTT_HOSTNAME			(const char*)"byzance.cz"

// default broker port
#define BOOTLOADER_DEFAULT_MQTT_PORT				(uint32_t)1883

// default broker username
#define BOOTLOADER_DEFAULT_MQTT_USERNAME			(const char*)"user"

// default broker password
#define BOOTLOADER_DEFAULT_MQTT_PASSWORD			(const char*)"pass"

// default wifi ssid
#define BOOTLOADER_DEFAULT_WIFI_SSID				(const char*)"ssid"

// default wifi password
#define BOOTLOADER_DEFAULT_WIFI_PASSWORD			(const char*)"pass"

// default hodnota bootloader reportu
#define BOOTLOADER_DEFAULT_REPORT					1

// default hodnota bootloader autobackupu
#define BOOTLOADER_DEFAULT_AUTOBACKUP				0

// default hodnota netsource
#define BOOTLOADER_DEFAULT_NETSOURCE				1

// default hodnota configured
#define BOOTLOADER_DEFAULT_CONFIGURED				0

void set_defaults(ExtMem *extmem);

#endif /* defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) */

#endif  /*  YODAG2_BOOTLOADER_DEFAUTLS_H */
