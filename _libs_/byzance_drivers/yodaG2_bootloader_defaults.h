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
#include "defaults.h"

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
