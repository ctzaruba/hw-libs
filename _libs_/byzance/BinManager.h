#ifndef BINMANAGER_H
#define BINMANAGER_H
 
#if defined(TARGET_BYZANCE_YODAG2) || \
    defined(TARGET_BYZANCE_YODAG3E)

#include "mbed.h"

#include "ExtMem.h"
#include "enum_binstate.h"
#include "struct_binary.h"

#include "IntMem.h"
#include "intmem_config.h"
#include "show_binary.h"

#include "byzance_debug.h"
#include "ByzanceLogger.h"

#ifndef BINMANAGER_DEBUGGING
#define BINMANAGER_DEBUGGING_LEVEL				DEBUG_LEVEL_NONE
#endif

#if BINMANAGER_DEBUGGING
	#if BINMANAGER_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define BINMANAGER_LOG(...);			ByzanceLogger::log(__VA_ARGS__);
	#else
		#define BINMANAGER_LOG(...);			{}
	#endif

	#if BINMANAGER_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define BINMANAGER_ERROR(...);			ByzanceLogger::error(__VA_ARGS__);
	#else
		#define BINMANAGER_ERROR(...);			{}
	#endif

	#if BINMANAGER_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define BINMANAGER_WARNING(...);		ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define BINMANAGER_WARNING(...);		{}
	#endif

	#if BINMANAGER_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define BINMANAGER_INFO(...);			ByzanceLogger::info(__VA_ARGS__);
	#else
		#define BINMANAGER_INFO(...);			{}
	#endif

	#if BINMANAGER_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define BINMANAGER_DEBUG(...);			ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define BINMANAGER_DEBUG(...);			{}
	#endif

	#if BINMANAGER_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define BINMANAGER_TRACE(...);			ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define BINMANAGER_TRACE(...);			{}
	#endif

#else
	#define BINMANAGER_LOG(...);				{}
	#define BINMANAGER_ERROR(...);				{}
	#define BINMANAGER_WARNING(...);			{}
	#define BINMANAGER_INFO(...);				{}
	#define BINMANAGER_DEBUG(...);				{}
	#define BINMANAGER_TRACE(...);				{}
#endif


class BinManager {

	public:

		static int init(ExtMem* extmem);

		/*
		 * param getters
		 */
		static int get_version_name(char c);
		static int get_version_major(char c);
		static int get_version_minor(char c);
		static int get_version_patch(char c);

		static int get_size(uint32_t size);
		static int get_crc(uint32_t crc);
		static int get_timestamp(uint32_t timestamp);

		static int get_build_id(char* build_id);
		static int get_name(char* name);
		static int get_state(bin_state_t state);

		/*
		 * param setters
		 */
		static int set_version_name(char c);
		static int set_version_major(char c);
		static int set_version_minor(char c);
		static int set_version_patch(char c);

		static int set_size(uint32_t size);
		static int set_crc(uint32_t crc);
		static int set_timestamp(uint32_t timestamp);

		static int set_build_id(char* build_id);
		static int set_name(char* name);
		static int set_state(bin_state_t state);

		/*
		 * more complex functions
		 */
		static int fix_build_id(const char* build_id);

	private:

		static	Mutex			_lock;
		static	ExtMem*			_extmem;

		static struct_binary	_bin_buffer;
		static struct_binary	_bin_backup;
		static struct_binary	_bin_firmware;
		static struct_binary	_bin_bootloader;

		BinManager(){};
		~BinManager(){};
  
};

#endif /* TARGETS DEFINED */
  
#endif /* BINMANAGER_H */
