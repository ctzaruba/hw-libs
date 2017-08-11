#ifndef BINMANAGER_H
#define BINMANAGER_H

#include "mbed.h"

#include "ExtMem.h"
#include "enum_binstate.h"
#include "struct_binary.h"

#include "IntMem.h"
#include "intmem_config.h"
#include "show_binary.h"

#include "byzance_debug.h"
#include "ByzanceLogger.h"
#include "StructRoutines.h"
#include "YODA_backup_firmware.h"
#include "enum_component.h"

struct bin_state {
	bool	backup_busy;
	bool	buffer_busy;
	bool	firmware_busy;
	bool	bootloader_busy;
	uint8_t	backup_perc;
	uint8_t	buffer_perc;
	uint8_t	firmware_perc;
	uint8_t	bootloader_perc;
};

typedef enum : int {
	BINMGR_BUILDID_FIXED		= 3,
	BINMGR_BACKUP_SKIPPED		= 2,
	BINMGR_BACKUP_STARTED		= 1,
	BINMGR_OK					= 0,
	BINMGR_ERROR_INIT	 		= -1,
	BINMGR_ERROR_MEMORY 		= -2,
	BINMGR_ERROR_BACKUP_FAILED 	= -3,
	BINMGR_ERROR_BACKUP_BUSY	= -4,
} binmgr_error_t;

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

		static int init(ExtMem* extmem, IntMem* intmem);

		/*
		 * param getters
		 */
		static int get_version_name(bin_component_t comp, char c);
		static int get_version_major(bin_component_t comp, char c);
		static int get_version_minor(bin_component_t comp, char c);
		static int get_version_patch(bin_component_t comp, char c);

		static int get_version_ascii(bin_component_t comp, char* version);

		static int get_size(bin_component_t comp, uint32_t size);
		static int get_crc(bin_component_t comp, uint32_t crc);
		static int get_timestamp(bin_component_t comp, uint32_t timestamp);

		static int get_build_id(bin_component_t comp, char* build_id);
		static int get_name(bin_component_t comp, char* name);
		static int get_state(bin_component_t comp, bin_state_t state);

		/*
		 * param setters
		 */
		static int set_version_name(bin_component_t comp, char c);
		static int set_version_major(bin_component_t comp, char c);
		static int set_version_minor(bin_component_t comp, char c);
		static int set_version_patch(bin_component_t comp, char c);

		static int set_size(bin_component_t comp, uint32_t size);
		static int set_crc(bin_component_t comp, uint32_t crc);
		static int set_timestamp(bin_component_t comp, uint32_t timestamp);

		static int set_build_id(bin_component_t comp, char* build_id);
		static int set_name(bin_component_t comp, char* name);
		static int set_state(bin_component_t comp, bin_state_t state);

		/*
		 * is specified component busy?
		 */
		static bool is_busy(bin_component_t comp);

		/*
		 * is some component busy?
		 */
		static bool is_busy();

		/*
		 * percentage of progress of specified component
		 */
		static bool get_perc(bin_component_t comp, uint8_t perc);

		/*
		 * get the whole binary structure info
		 */
		static bool get_bin_info(bin_component_t comp, struct_binary* bin);

		/*
		 * more complex functions
		 */
		static int yield();


		static int fix_build_id(const char* build_id);

		/*
		 * @param forced - ignore build_id check; take into account only validity of backup
		 */
		static int backup_start(bool check_build_id = false);

		static int backup_stop();

		static int buffer_erase(size_t size);

	private:

		//static	Mutex			_lock;
		static	ExtMem*			_extmem;
		static	IntMem*			_intmem;

		static	struct_binary	_bin_buffer;
		static	struct_binary	_bin_backup;
		static	struct_binary	_bin_firmware;
		static	struct_binary	_bin_bootloader;

		static	bin_state		_state;

	    // used for backup procedure
	    static	uint32_t		_backup_index;  	// current part
	    static	uint32_t		_backup_counter;	// number of all parts

		// variables used for long-term erase
		static uint32_t			_erase_index;
		static uint32_t			_erase_counter;

	    static void 			_backup_function();

	    static void 			_erase_function();

	    static int 				_save_binary(bin_component_t comp);

	    static struct_binary*	_component_ptr(bin_component_t comp);

	    /*
	     * set specified component busy status
	     */
	    static bool 			_set_busy(bin_component_t comp);

		BinManager(){};
		~BinManager(){};
  
};

#endif /* BINMANAGER_H */
