#ifndef CONFIGURATOR_H
#define CONFIGURATOR_H

#include "mbed.h"

#include "ExtMem.h"
#include "struct_config_yoda.h"
#include "StructRoutines.h"

#include "byzance_debug.h"
#include "ByzanceLogger.h"

typedef enum : int {
	CONFIG_OK					= 0,
	CONFIG_ERROR_MEMORY 		= -1,
	CONFIG_ERROR_FAILED 		= -2,
	CONFIG_ERROR_BUSY			= -3,
	CONFIG_ERROR_UNINITIALISED  = -4,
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


#define CONFIGURATOR_DEFAULT_TIMEOUT	300

#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) || \
	defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)

#define CONFIGURATOR_MUTEX_DEFINITION_H

#define CONFIGURATOR_MUTEX_DEFINITION_C

#define	CONFIGURATOR_MUTEX_LOCK

#define	CONFIGURATOR_MUTEX_UNLOCK

#else

#define CONFIGURATOR_MUTEX_DEFINITION_H	static	Mutex _lock

#define CONFIGURATOR_MUTEX_DEFINITION_C	Mutex	Configurator::_lock

#define	CONFIGURATOR_MUTEX_LOCK \
	if(_lock.lock(ms)!=osOK){\
		CONFIGURATOR_ERROR("config: config variable was not locked\n");\
		return CONFIG_ERROR_BUSY;\
	}\

#define	CONFIGURATOR_MUTEX_UNLOCK _lock.unlock()

#endif

#define CONFIGURATOR_INIT_CHECK 	if(!_initialised){\
	CONFIGURATOR_ERROR("config: trying to get/set config but Configurator is not initiased yet\n");\
	return CONFIG_ERROR_UNINITIALISED;\
	}\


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
		static int get_flashflag(uint32_t* val, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int get_autobackup(uint32_t* val, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int get_wdenable(uint32_t* val, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int get_wdtime(uint32_t* val, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int get_blreport(uint32_t* val, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int get_netsource(uint32_t* val, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int get_configured(uint32_t* val, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int get_launched(uint32_t* val, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int get_alias(char* val, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int get_trusted(uint32_t* val, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int get_backuptime(uint32_t* val, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int get_webview(uint32_t* val, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int get_webport(uint32_t* val, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int get_timeoffset(uint32_t* val, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int get_timesync(uint32_t* val, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int get_lowpanbr(uint32_t* val, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int get_restartbl(uint32_t* val, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);

		/*
		 * param setters
		 */
		static int set_flashflag(uint32_t val, bool save = true, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int set_autobackup(uint32_t val, bool save = true, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int set_wdenable(uint32_t val, bool save = true, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int set_wdtime(uint32_t val, bool save = true, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int set_blreport(uint32_t val, bool save = true, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int set_netsource(uint32_t val, bool save = true, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int set_configured(uint32_t val, bool save = true, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int set_launched(uint32_t val, bool save = true, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int set_alias(const char* val, bool save = true, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int set_trusted(uint32_t trusted, bool save = true, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int set_backuptime(uint32_t val, bool save = true, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int set_webview(uint32_t val, bool save = true, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int set_webport(uint32_t val, bool save = true, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int set_timeoffset(uint32_t val, bool save = true, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int set_timesync(uint32_t val, bool save = true, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int set_lowpanbr(uint32_t val, bool save = true, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);
		static int set_restartbl(uint32_t val, bool save = true, uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);

	private:

		static	int					_save_config();

		static	ExtMem*				_extmem;

		static	struct_config_yoda	_config;

		static bool 				_initialised;

		CONFIGURATOR_MUTEX_DEFINITION_H;

		Configurator(){};
		~Configurator(){};
  
};

#endif /* CONFIGURATOR_H */
