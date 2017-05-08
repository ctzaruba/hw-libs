#ifndef YODA_BOOTLOADER_DEFAULTS_H
#define YODA_BOOTLOADER_DEFAULTS_H

#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) || \
	defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)

#include "mbed.h"
#include "ExtMem.h"
#include "extmem_config.h"
#include "support_functions.h"
#include "YODA_bootloader_version.h"
#include "struct_binary.h"
#include "struct_mqtt.h"
#include "struct_config_yoda.h"
#include "struct_wifi_credentials.h"
#include "struct_wifi_module.h"
#include "struct_defaults.h"
#include "StructRoutines.h"
#include "enum_trusted.h"

#include "ByzanceLogger.h"
#include "byzance_debug.h"

#ifndef DEFAULTS_DEBUGGING_LEVEL
#define DEFAULTS_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if DEFAULTS_DEBUGGING
	#if DEFAULTS_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define DEFAULTS_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define DEFAULTS_LOG(...);		{}
	#endif

	#if DEFAULTS_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define DEFAULTS_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define DEFAULTS_ERROR(...);		{}
	#endif

	#if DEFAULTS_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define DEFAULTS_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define DEFAULTS_WARNING(...);	{}
	#endif

	#if DEFAULTS_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define DEFAULTS_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define DEFAULTS_INFO(...);	{}
	#endif

	#if DEFAULTS_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define DEFAULTS_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define DEFAULTS_DEBUG(...);		{}
	#endif

	#if DEFAULTS_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define DEFAULTS_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define DEFAULTS_TRACE(...);		{}
	#endif

#else
	#define DEFAULTS_LOG(...);		{}
	#define DEFAULTS_ERROR(...);		{}
	#define DEFAULTS_WARNING(...);	{}
	#define DEFAULTS_INFO(...);		{}
	#define DEFAULTS_DEBUG(...);		{}
	#define DEFAULTS_TRACE(...);		{}
#endif

typedef enum : unsigned char {
	DEFAULTS_OK				= 0x00, // vše ok
	DEFAULTS_CHANGED		= 0x01,
	DEFAULTS_ERROR			= 0xFF
} Defaults_t;

void set_defaults(ExtMem *extmem, struct_config_yoda *config, char* prefix, bool forced = 0);

#endif /* TARGETS DEFINED */

#endif  /*  YODA_BOOTLOADER_DEFAUTLS_H */
