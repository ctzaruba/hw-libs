#ifndef DEVICEG2_BOOTLOADER_DEFAULTS_H
#define DEVICEG2_BOOTLOADER_DEFAULTS_H

#if defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) ||  defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)

// HAL bootloader compatibility
#include "main.h"
#include "deviceG2_leds.h"
#ifdef __cplusplus
 extern "C" {
#endif

#include "IntMem.h"
#include "intmem_config.h"

typedef enum : unsigned char {
	DEFAULTS_OK				= 0x00, // vše ok
	DEFAULTS_CHANGED		= 0x01,
	DEFAULTS_ERROR			= 0xFF
} Defaults_t;

void set_defaults(IntMem *intmem);

// HAL bootloader compatibility
#ifdef __cplusplus
}
#endif

#endif /* defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) ||  defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER) */

#endif  /*  DEVICEG2_BOOTLOADER_DEFAUTLS_H */
