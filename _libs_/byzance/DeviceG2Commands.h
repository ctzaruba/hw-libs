#if defined(TARGET_BYZANCE_WRLSKITG2) || \
    defined(TARGET_BYZANCE_BUSKITG2)

#ifndef DEVICEG2_COMMANDS_H
#define DEVICEG2_COMMANDS_H

#include "mbed.h"

#include "Byzance_DEVICEG2.h"
#include "ByzanceLogger.h"
#include "intmem_config.h"
#include "picojson.h"
#include "error_codes.h"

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

class Sender;

class DeviceG2Commands {

public:

	static void 	init(picojson::object* json_outcomming, struct_config_device* config, IntMem* intmem, Sender *sender);
	static uint32_t	process(picojson::value& json_data_incomming, string& subtopic_incomming);
   
protected:

	static IntMem *_intmem;
	static Sender *_sender;
  
  static picojson::object*	_json_outcomming;

	static struct_config_device*	_config;

	static Callback<void(worker_result*)>	_req_done;

private:
    
    DeviceG2Commands() {};
    ~DeviceG2Commands() {};
};

#endif /* DEVICEG2_COMMANDS_H */

#endif /* TARGETS DEFINED */
