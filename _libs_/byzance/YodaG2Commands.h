#if defined(TARGET_BYZANCE_YODAG2)

#ifndef YODAG2_COMMANDS_H
#define YODAG2_COMMANDS_H

#include "mbed.h"

#include "Byzance_YODAG2.h"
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
#include "YodaG2_binary_routines.h"
#include "typedef_component.h"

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

typedef enum : unsigned char {
	COMMANDS_TASK_NONE		= 0x00, // vše ok
	COMMANDS_TASK_ERASE		= 0x011 // nepodarilo se mazani
} CommandsTask_t;

class YodaG2Commands {

public:

    /** Init
     *
     * TODO add long description
     *
     * @param extmem TODO doplnit
     * @param intmem TODO doplnit
     * @param _extmem TODO doplnit
     * @param _intmem TODO doplnit
     * @param json_outcomming TODO doplnit
     *
     * @return TODO doplnit
     */
	static void		init(picojson::object* json_outcomming, ExtMem* extmem, IntMem* intmem);

	/** TODO add brief
     *
     * TODO add long description
     *
     * @param json_data_incomming TODO doplnit
     * @param json_object_outcomming TODO doplnit
     * @param subtopic_incomming TODO doplnit
     *
     * @return 0 - je to OK
     * @return 1 - neni to ok
     * @return -1 - patrick sbira bavlnu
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
     * @param yield TODO doplnit
     *
     * @return TODO doplnit
     */
	static void yield();

	// need attention callback
	/** TODO add brief
     *
     * TODO add long description
     *
     * @param bool
     *
     * @return TODO doplnit
     */
	static void attach_need_attention(void (*function)(bool));
	template<typename T>

	/** TODO add brief
     *
     * TODO add long description
     *
     * @param bool
     *
     * @return TODO doplnit
     */
	static void attach_need_attention(T *object, void (T::*member)(bool)) {
		_need_attention.attach(object, member);
	}

	// done callback
	/** TODO add brief
     *
     * TODO add long description
     *
     * @param int
     *
     * @return TODO doplnit
     */
	static void attach_done(void (*function)(int));
	template<typename T>

	/** TODO add brief
     *
     * TODO add long description
     *
     * @param int
     *
     * @return TODO doplnit
     */
	static void attach_done(T *object, void (T::*member)(int)) {
		_req_done.attach(object, member);
	}
   
protected:

	static ExtMem	*_extmem;
	static IntMem 	*_intmem;

	static picojson::object	*_json_outcomming;

	static uint32_t		_bin_crc_calculated;
	static uint32_t		_bin_crc_received;
	static uint32_t		_part_index_expected;
	static uint32_t		_bin_size_written;

	static uint32_t			_erase_index;
	static uint32_t			_erase_counter;

	static CommandsTask_t	_task;

	static Callback<void(bool)> _need_attention;

	static Callback<void(int)> _req_done;

private:
    
    YodaG2Commands() {};
    ~YodaG2Commands() {};
};

#endif /* YODAG2_COMMANDS_H */

#endif
