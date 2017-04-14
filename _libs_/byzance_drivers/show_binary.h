#ifndef SHOW_BINARY_H
#define SHOW_BINARY_H
   
#include "mbed.h"
#include "extmem.h"
#include "extmem_config.h"
#include "support_functions.h"
#include "yodaG2_bootloader_version.h"
#include "struct_binary.h"
#include "struct_mqtt.h"
#include "struct_config_yoda.h"
#include "struct_wifi_credentials.h"
#include "struct_wifi_module.h"
#include "struct_defaults.h"
#include "StructRoutines.h"
#include "enum_trusted.h"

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

void show_binary(struct_binary* bin);

#endif /* SHOW_BINARY_H */