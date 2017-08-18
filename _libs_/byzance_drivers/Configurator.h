#ifndef CONFIGURATOR_H
#define CONFIGURATOR_H

#include "mbed.h"

#include "ExtMem.h"
#include "struct_config_yoda.h"

#include "byzance_debug.h"
#include "ByzanceLogger.h"

typedef enum : int {
	CONFIG_OK					= 0,
	CONFIG_ERROR_MEMORY 		= -1,
	CONFIG_ERROR_FAILED 		= -2,
	CONFIG_ERROR_BUSY			= -3,
} config_error_t;

#ifndef CONFIGURATOR_DEBUGGING
#define CONFIGURATOR_DEBUGGING_LEVEL				DEBUG_LEVEL_NONE
#endif

#if defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
extern void bootloader_print(const char* format, ...);
#endif

/*
 * determine log destination
 */
#if defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
	#define INTERFACE_LOG bootloader_print
#elif defined(TARGET_BYZANCE_YODAG3E)
	#define INTERFACE_LOG ByzanceLogger::log
#endif

#if defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
	#define INTERFACE_ERROR bootloader_print
#elif defined(TARGET_BYZANCE_YODAG3E)
	#define INTERFACE_ERROR ByzanceLogger::error
#endif

#if defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
	#define INTERFACE_WARNING bootloader_print
#elif defined(TARGET_BYZANCE_YODAG3E)
	#define INTERFACE_WARNING ByzanceLogger::warning
#endif

#if defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
	#define INTERFACE_INFO bootloader_print
#elif defined(TARGET_BYZANCE_YODAG3E)
	#define INTERFACE_INFO ByzanceLogger::info
#endif

#if defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
	#define INTERFACE_DEBUG bootloader_print
#elif defined(TARGET_BYZANCE_YODAG3E)
	#define INTERFACE_DEBUG ByzanceLogger::debug
#endif

#if defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
	#define INTERFACE_TRACE bootloader_print
#elif defined(TARGET_BYZANCE_YODAG3E)
	#define INTERFACE_TRACE ByzanceLogger::trace
#endif

#if CONFIGURATOR_DEBUGGING
	#if CONFIGURATOR_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define CONFIGURATOR_LOG(...);			INTERFACE_LOG(__VA_ARGS__);
	#else
		#define CONFIGURATOR_LOG(...);			{}
	#endif

	#if CONFIGURATOR_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define CONFIGURATOR_ERROR(...);			INTERFACE_ERROR(__VA_ARGS__);
	#else
		#define CONFIGURATOR_ERROR(...);			{}
	#endif

	#if CONFIGURATOR_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define CONFIGURATOR_WARNING(...);		INTERFACE_WARNING(__VA_ARGS__);
	#else
		#define CONFIGURATOR_WARNING(...);		{}
	#endif

	#if CONFIGURATOR_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define CONFIGURATOR_INFO(...);			INTERFACE_INFO(__VA_ARGS__);
	#else
		#define CONFIGURATOR_INFO(...);			{}
	#endif

	#if CONFIGURATOR_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define CONFIGURATOR_DEBUG(...);			INTERFACE_DEBUG(__VA_ARGS__);
	#else
		#define CONFIGURATOR_DEBUG(...);			{}
	#endif

	#if CONFIGURATOR_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define CONFIGURATOR_TRACE(...);			INTERFACE_TRACE(__VA_ARGS__);
	#else
		#define CONFIGURATOR_TRACE(...);			{}
	#endif

#else
	#define CONFIGURATOR_LOG(...);				{}
	#define CONFIGURATOR_ERROR(...);				{}
	#define CONFIGURATOR_WARNING(...);			{}
	#define CONFIGURATOR_INFO(...);				{}
	#define CONFIGURATOR_DEBUG(...);				{}
	#define CONFIGURATOR_TRACE(...);				{}
#endif


class Configurator {

	public:

		static int init(ExtMem* extmem);

		/*
		 * return 0 - untouched
		 * return negative - error
		 * return positive - ok
		 */
		static int set_defaults(bool forced = 0);

		/*
		 * param getters
		 */
		static int set_flashflag();
		static int set_autobackup();
		static int set_wd_enabled();
		static int set_wd_time();
		static int set_blreport();
		static int set_netsource();
		static int set_configured();
		static int set_launched();
		static int set_alias();
		static int set_trusted();
		static int set_backuptime();
		static int set_webview();
		static int set_webport();
		static int set_timeoffset();
		static int set_timesync();
		static int set_lowpanbr();
		static int set_restartbl();

		/*
		 * param setters
		 */


	private:

		static	ExtMem*				_extmem;

		static	struct_config_yoda	_config;

		Configurator(){};
		~Configurator(){};
  
};

#endif /* CONFIGURATOR_H */
