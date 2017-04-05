#if defined(TARGET_BYZANCE_YODAG2)

#ifndef YODAG2_BINARY_ROUTINES_H
#define YODAG2_BINARY_ROUTINES_H

#include "mbed.h"

#include "error_codes.h"
#include "IntMem.h"
#include "ExtMem.h"
#include "intmem_config.h"
#include "extmem_config.h"
#include "struct_binary.h"
#include "struct_config_yoda.h"
#include "typedef_component.h"
#include "register_debug.h"

#if !defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
#include "byzance_debug.h"
#include "ByzanceLogger.h"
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

typedef enum{
	MODE_FLASH		= 0x00, // flashuju z bufferu do MCU
	MODE_RESTORE	= 0x01, // flashuju z backupu do MCU
} FlashMode_t;

uint32_t update_yoda_component(Component_t component, ExtMem *extmem, IntMem *intmem);
uint32_t backup_firmware(ExtMem *extmem, IntMem *intmem, Serial &pc, DigitalOut &led_grn);
uint32_t flash_firmware(FlashMode_t mode, ExtMem *extmem, IntMem* intmem, Serial &pc, DigitalOut &led_grn);

// used in bootloader
void 	show_binary_info(struct_binary *bin, const char* prefix, Serial &serial);

#endif /* YODAG2_BINARY_ROUTINES_H */

#endif
