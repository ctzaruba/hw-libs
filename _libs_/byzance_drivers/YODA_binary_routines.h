#if defined(TARGET_BYZANCE_YODAG2) || \
    defined (TARGET_BYZANCE_YODAG3E)

#ifndef YODA_BINARY_ROUTINES_H
#define YODA_BINARY_ROUTINES_H

#include "mbed.h"

#include "error_codes.h"
#include "IntMem.h"
#include "ExtMem.h"
#include "intmem_config.h"
#include "extmem_config.h"
#include "struct_binary.h"
#include "struct_config_yoda.h"
#include "enum_component.h"

#include "byzance_debug.h"
#include "ByzanceLogger.h"

#include "BinManager.h"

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

typedef enum{
	UPDATE_ERROR_OK,
	UPDATE_ERROR_LOAD,
	UPDATE_ERROR_SIZE,
	UPDATE_ERROR_INVALID,
	UPDATE_ERROR_ERASE,
	UPDATE_ERROR_READ,
	UPDATE_ERROR_WRITE,
} UpdateError_t;

uint32_t update_yoda_component(bin_component_t component, ExtMem *extmem, IntMem *intmem);
uint32_t flash_firmware(FlashMode_t mode, ExtMem *extmem, IntMem* intmem, DigitalOut *led);

#endif /* YODA_BINARY_ROUTINES_H */

#endif /* TARGETS DEFINED */
