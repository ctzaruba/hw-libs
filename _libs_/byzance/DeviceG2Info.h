#if defined(TARGET_BYZANCE_WRLSKITG2) || \
    defined(TARGET_BYZANCE_BUSKITG2)

#ifndef DEVICEG2_INFO_H
#define DEVICEG2_INFO_H

#include "mbed.h"

#include "Byzance_DEVICEG2.h"
#include "ByzanceLogger.h"
#include "intmem_config.h"
#include "picojson.h"
#include "error_codes.h"
#include "memsize.h"
#include "struct_binary.h"

#ifndef TOPIC_INFO_DEBUGGING_LEVEL
#define TOPIC_INFO_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if TOPIC_INFO_DEBUGGING
	#if TOPIC_INFO_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define TOPIC_INFO_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define TOPIC_INFO_LOG(...);		{}
	#endif

	#if TOPIC_INFO_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define TOPIC_INFO_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define TOPIC_INFO_ERROR(...);		{}
	#endif

	#if TOPIC_INFO_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define TOPIC_INFO_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define TOPIC_INFO_WARNING(...);	{}
	#endif

	#if TOPIC_INFO_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define TOPIC_INFO_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define TOPIC_INFO_INFO(...);	{}
	#endif

	#if TOPIC_INFO_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define TOPIC_INFO_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define TOPIC_INFO_DEBUG(...);		{}
	#endif

	#if TOPIC_INFO_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define TOPIC_INFO_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define TOPIC_INFO_TRACE(...);		{}
	#endif

#else
	#define TOPIC_INFO_LOG(...);		{}
	#define TOPIC_INFO_ERROR(...);		{}
	#define TOPIC_INFO_WARNING(...);	{}
	#define TOPIC_INFO_INFO(...);		{}
	#define TOPIC_INFO_DEBUG(...);		{}
	#define TOPIC_INFO_TRACE(...);		{}
#endif

class DeviceG2Info {

public:

	static void		init(picojson::object* json_outcomming, struct_config_device *config, IntMem* intmem, Sender *sender);
	static uint32_t	process(picojson::value& json_data_incomming, string& subtopic_incomming);
   
protected:

	static IntMem *_intmem;
	static Sender *_sender;

	static picojson::object*	_json_outcomming;

	static struct_config_device*	_config;

	static Callback<void(worker_result*)>	_req_done;

private:
    
    DeviceG2Info() {};
    ~DeviceG2Info() {};
};

#endif /* DEVICEG2_INFO_H */

#endif /* TARGETS DEFINED */
