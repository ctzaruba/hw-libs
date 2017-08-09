#if defined(TARGET_BYZANCE_YODAG2) || \
    defined(TARGET_BYZANCE_YODAG3E)

#ifndef YODA_COMMANDS_H
#define YODA_COMMANDS_H

#include "mbed.h"

#include "YODA_general.h"
#include "ByzanceLogger.h"
#include "MQTTClient.h"
#include "extmem_config.h"

#include "error_codes.h"

// kvuli resetartu, ktery potrebuje vyblit odpoved driv nez se restartuje
#include "ByzanceClient.h"

#include "byzance_debug.h"

#include "picojson.h"
#include "base64.h"
#include <math.h> // round()

#include "struct_binary.h"
#include "YODA_binary_routines.h"
#include "enum_component.h"
#include "struct_worker_result.h"

#include "show_binary.h"
#include "enum_binstate.h"

#ifndef TOPIC_COMMANDS_DEBUGGING_LEVEL
#define TOPIC_COMMANDS_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if TOPIC_COMMANDS_DEBUGGING
	#if TOPIC_COMMANDS_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define TOPIC_COMMANDS_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define TOPIC_COMMANDS_LOG(...);		{}
	#endif

	#if TOPIC_COMMANDS_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define TOPIC_COMMANDS_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define TOPIC_COMMANDS_ERROR(...);		{}
	#endif

	#if TOPIC_COMMANDS_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define TOPIC_COMMANDS_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define TOPIC_COMMANDS_WARNING(...);	{}
	#endif

	#if TOPIC_COMMANDS_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define TOPIC_COMMANDS_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define TOPIC_COMMANDS_INFO(...);	{}
	#endif

	#if TOPIC_COMMANDS_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define TOPIC_COMMANDS_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define TOPIC_COMMANDS_DEBUG(...);		{}
	#endif

	#if TOPIC_COMMANDS_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define TOPIC_COMMANDS_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define TOPIC_COMMANDS_TRACE(...);		{}
	#endif

#else
	#define TOPIC_COMMANDS_LOG(...);		{}
	#define TOPIC_COMMANDS_ERROR(...);		{}
	#define TOPIC_COMMANDS_WARNING(...);	{}
	#define TOPIC_COMMANDS_INFO(...);		{}
	#define TOPIC_COMMANDS_DEBUG(...);		{}
	#define TOPIC_COMMANDS_TRACE(...);		{}
#endif


#define BIN_UPLOAD_TIMEOUT	60000 // miliseconds

class YODACommands {

public:

    /** Init
     *
     * TODO add long description
     *
     * @param json_outcomming TODO doplnit
     * @param extmem TODO doplnit
     * @param intmem TODO doplnit
     *
     */
	static void		init(picojson::object* json_outcomming, struct_config_yoda* config, ExtMem* extmem, IntMem* intmem);

    /** Init
     *
     * TODO add long description
     *
     * @param topic TODO doplnit
     * @param msgid TODO doplnit
     *
     */
	static void init_slow(string* topic, string* msgid);

	/** TODO add brief
     *
     * TODO add long description
     *
     * @param json_data_incomming TODO doplnit
     * @param json_object_outcomming TODO doplnit
     * @param subtopic_incomming TODO doplnit
     *
     */
	static void		process(picojson::value& json_data_incomming, string& subtopic_incomming);

	/** TODO add brief
     *
     * TODO add long description
     *
     * @param version TODO doplnit
     * @param version_name TODO doplnit
     * @param version_major TODO doplnit
     * @param version_minor TODO doplnit
     * @param version_patch TODO doplnit
     *
     * @return TODO doplnit
     */
	static uint8_t parse_version(string * version, uint8_t * version_name, uint8_t * version_major, uint8_t * version_minor, uint8_t * version_patch);

    /** TODO add brief
     *
     * TODO add long description
     *
     */
	static void yield();

	/** TODO add brief
     *
     * TODO add long description
     *
     * @param bool
     *
     */
	//static void attach_state_changed(void (*function)(CommandsState_t));

	/** TODO add brief
     *
     * TODO add long description
     *
     * @param bool
     *
     */
	/*
    template<typename T>
	static void attach_state_changed(T *object, void (T::*member)(bool)) {
		_state_changed.attach(object, member);
	}
	*/

	/** TODO add brief
     *
     * TODO add long description
     *
     * @param worker_result
     *
     */
	static void attach_done(void (*function)(worker_result*));

	/** TODO add brief
     *
     * TODO add long description
     *
     * @param worker_result
     *
     */
	template<typename T>
	static void attach_done(T *object, void (T::*member)(worker_result*));

protected:

	static ExtMem*	_extmem;
	static IntMem*	_intmem;

	static picojson::object*	_json_outcomming;

	static struct_config_yoda*	_config;

	static uint32_t		_bin_crc_calculated;
	static uint32_t		_bin_crc_received;
	static uint32_t		_part_index_expected;
	static uint32_t		_bin_size_written;

	//static CommandsState_t	_state;

	// callbacks
	static Callback<void(worker_result*)>	_req_done;

	//static Callback<void(CommandsState_t)>	_state_changed;

	// topics used for long-term tasks
	static string*	_slow_topic;
	static string*	_slow_msgid;
	
	// variables used for long-term erase
	static uint32_t		_erase_index;
	static uint32_t		_erase_counter;

	// must be static
	static struct_binary _working_bin;

	// is started when upload starts
	// and reseted when binary part comes
	// if timeout is too long, update process is stopped
	static Timer		_timer_upload;

private:
    
    YODACommands() {};
    ~YODACommands() {};
};

#endif /* YODA_COMMANDS_H */

#endif /* TARGETS DEFINED */
