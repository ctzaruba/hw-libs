#ifndef BINMANAGER_H
#define BINMANAGER_H

#include "mbed.h"

#include "ExtMem.h"
#include "enum_binstate.h"
#include "struct_binary.h"

#include "IntMem.h"
#include "intmem_config.h"

#include "byzance_debug.h"
#include "ByzanceLogger.h"
#include "StructRoutines.h"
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
	BINMGR_ERASED				= 4,
	BINMGR_FIXED				= 3,
	BINMGR_SKIPPED				= 2,
	BINMGR_BACKUP_STARTED		= 1,
	BINMGR_OK					= 0,
	BINMGR_ERROR_INIT	 		= -1,
	BINMGR_ERROR_MEMORY 		= -2,
	BINMGR_ERROR_FAILED 		= -3,
	BINMGR_ERROR_BUSY			= -4,
} binmgr_error_t;

#ifndef BINMANAGER_DEBUGGING
#define BINMANAGER_DEBUGGING_LEVEL				DEBUG_LEVEL_NONE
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

#if BINMANAGER_DEBUGGING
	#if BINMANAGER_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define BINMANAGER_LOG(...);			INTERFACE_LOG(__VA_ARGS__);
	#else
		#define BINMANAGER_LOG(...);			{}
	#endif

	#if BINMANAGER_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define BINMANAGER_ERROR(...);			INTERFACE_ERROR(__VA_ARGS__);
	#else
		#define BINMANAGER_ERROR(...);			{}
	#endif

	#if BINMANAGER_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define BINMANAGER_WARNING(...);		INTERFACE_WARNING(__VA_ARGS__);
	#else
		#define BINMANAGER_WARNING(...);		{}
	#endif

	#if BINMANAGER_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define BINMANAGER_INFO(...);			INTERFACE_INFO(__VA_ARGS__);
	#else
		#define BINMANAGER_INFO(...);			{}
	#endif

	#if BINMANAGER_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define BINMANAGER_DEBUG(...);			INTERFACE_DEBUG(__VA_ARGS__);
	#else
		#define BINMANAGER_DEBUG(...);			{}
	#endif

	#if BINMANAGER_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define BINMANAGER_TRACE(...);			INTERFACE_TRACE(__VA_ARGS__);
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
		 * return 0 - untouched
		 * return negative - error
		 * return positive - ok
		 */
		static int _fix_component(bin_component_t comp, bool forced = 0);

		/*
		 * return 0 - untouched
		 * return negative - error
		 * return positive - ok
		 */
		static int set_defaults(bool forced = 0);

		/*
		 * param getters
		 */
		static int get_version_name(bin_component_t comp, char* val);
		static int get_version_major(bin_component_t comp, char* val);
		static int get_version_minor(bin_component_t comp, char* val);
		static int get_version_patch(bin_component_t comp, char* val);

		static int get_version_ascii(bin_component_t comp, char* val);

		static int get_size(bin_component_t comp, uint32_t* val);
		static int get_crc(bin_component_t comp, uint32_t* val);
		static int get_timestamp(bin_component_t comp, uint32_t* val);

		static int get_build_id(bin_component_t comp, char* val);
		static int get_name(bin_component_t comp, char* val);
		static int get_state(bin_component_t comp, bin_state_t* val);

		/*
		 * param setters
		 */
		static int set_version_name(bin_component_t comp, char val);
		static int set_version_major(bin_component_t comp, char val);
		static int set_version_minor(bin_component_t comp, char val);
		static int set_version_patch(bin_component_t comp, char val);

		static int set_size(bin_component_t comp, uint32_t val);
		static int set_crc(bin_component_t comp, uint32_t val);
		static int set_timestamp(bin_component_t comp, uint32_t val);

		static int set_build_id(bin_component_t comp, char* val);
		static int set_name(bin_component_t comp, char* val);
		static int set_state(bin_component_t comp, bin_state_t val);

		/*
		 * is specified component busy?
		 */
		static bool is_busy(bin_component_t comp);

		/*
		 * is some component busy?
		 */
		static bool is_busy();

		/*
		 * set some component busy
		 */
		static bool set_busy(bin_component_t comp, bool busy);

		/*
		 * percentage of progress of specified component
		 */
		static bool get_progress(bin_component_t comp, uint8_t* val);

		/*
		 * percentage of progress of specified component
		 */
		static bool set_progress(bin_component_t comp, uint8_t val);

		/*
		 * get the whole binary structure info
		 */
		static bool get_bin_info(bin_component_t comp, struct_binary* bin);

		static void show_binary(bin_component_t comp);

		static void show_binary(struct_binary* bin);

		/*
		 * more complex functions
		 */
		static int yield();

		static int restore_processes();

		static int fix_build_id(const char* build_id);

		static int fix_bootloader(const char name, const char major, const char minor, const char patch);

		/*
		 * @param forced - ignore build_id check; take into account only validity of backup
		 */
		static int backup_start(bool check_build_id = false);

		static int backup_stop();

		static int buffer_check(struct_binary* bin);

		// erase function included inside
		static int buffer_prepare(struct_binary* bin);

		static void buffer_erase(uint32_t size);

		/** TODO add brief
	     *
	     * TODO add long description
	     *
	     * @param bool
	     *
	     */
		static void attach_state_changed(void (*function)(bin_component_t comp, bin_state_t state));

		/** TODO add brief
	     *
	     * TODO add long description
	     *
	     * @param bool
	     *
	     */
	    template<typename T>
		static void attach_state_changed(T *object, void (T::*member)(bin_component_t comp, bin_state_t state)) {
			_state_changed.attach(object, member);
		}

		/** TODO add brief
	     *
	     * TODO add long description
	     *
	     * @param bool
	     *
	     */
		static void attach_led_blink(void (*function)(void));

		/** TODO add brief
	     *
	     * TODO add long description
	     *
	     * @param bool
	     *
	     */
	    template<typename T>
		static void attach_led_blink(T *object, void (T::*member)(void)) {
			_led_blink.attach(object, member);
		}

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

		// state changed callback
		static Callback<void(bin_component_t comp, bin_state_t state)>	_state_changed;

		// led blink callback
		static Callback<void(void)>	_led_blink;

		static int	 			_backup_prepare();

	    static int	 			_backup_function();

	    static int	 			_erase_function();

	    /*
	     * @return 0 - ok
	     * @return number - error
	     */
	    static int 				_save_binary(bin_component_t comp);

	    static void				_copy_binary(bin_component_t dest, bin_component_t src, bool copy_state = 1);

	    static void 			_copy_binary(bin_component_t dest, struct_binary* src, bool copy_state = 1);

	    static struct_binary*	_component_ptr(bin_component_t comp);

	    /*
	     * set specified component busy status
	     */
	    static bool 			_set_busy(bin_component_t comp);

		BinManager(){};
		~BinManager(){};
  
};

#endif /* BINMANAGER_H */
