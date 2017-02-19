#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)

#ifndef DEVICEG2_BINARY_ROUTINES_H
#define DEVICEG2_BINARY_ROUTINES_H

// HAL bootloader compatibility
#if defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
#include "main.h"
#include "deviceG2_leds.h"
#ifdef __cplusplus
 extern "C" {
#endif
#endif

#include <stdint.h>
#include "IntMem.h"
#include "struct_config_device.h"
#include "struct_binary.h"

#if !defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) && !defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
#include "StructRoutines.h"
#include "byzance_debug.h"
#endif

#ifndef BINARY_DEBUGGING_LEVEL
#define BINARY_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if BINARY_DEBUGGING
	#if BINARY_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define BINARY_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define BINARY_LOG(...);		{}
	#endif

	#if BINARY_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define BINARY_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define BINARY_ERROR(...);		{}
	#endif

	#if BINARY_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define BINARY_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define BINARY_WARNING(...);	{}
	#endif

	#if BINARY_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define BINARY_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define BINARY_INFO(...);	{}
	#endif

	#if BINARY_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define BINARY_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define BINARY_DEBUG(...);		{}
	#endif

	#if BINARY_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define BINARY_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define BINARY_TRACE(...);		{}
	#endif

#else
	#define BINARY_LOG(...);		{}
	#define BINARY_ERROR(...);		{}
	#define BINARY_WARNING(...);	{}
	#define BINARY_INFO(...);		{}
	#define BINARY_DEBUG(...);		{}
	#define BINARY_TRACE(...);		{}
#endif

// #if for HAL bootloader compatibility
#if !defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) && !defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
uint32_t update_device_bootloader(IntMem *intmem);
#endif

// #if for HAL bootloader compatibility
#if defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
uint32_t swap_device_firmware(IntMem *intmem);

void shor_binary_info(struct_binary *bin, const char* prefix);
#endif

#endif /* DEVICEG2_BINARY_ROUTINES_H */

// HAL bootloader compatibility
#if defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
#ifdef __cplusplus
}
#endif
#endif

#endif /* defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2) */
