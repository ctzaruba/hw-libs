#if defined(TARGET_BYZANCE_YODAG2) || \
    defined(TARGET_BYZANCE_YODAG3E)

#ifndef YODA_INFO_H
#define YODA_INFO_H

#include "mbed.h"
#include "ByzanceCore.h"

#include "ExtMem.h"
#include "ESP8266.h"
#include "ByzanceLogger.h"
#include "extmem_config.h"
#include "picojson.h"
#include "error_codes.h"
#include "memsize.h"
#include "EthernetInterface.h"
#include "struct_binary.h"
#include "struct_mqtt.h"
#include "struct_wifi_credentials.h"
#include "struct_worker_result.h"
#include "struct_config_yoda.h"
#include "DevList.h"
#include "support_functions.h"
#include "Console.h"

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

class YODAInfo {

public:

    /** Init
     *
     * TODO add long description
     *
     * @param json_outcomming TODO doplnit
     * @param extmem TODO doplnit
     */
	static void		init(picojson::object* json_outcomming, struct_config_yoda *config, ExtMem *extmem);

	static void		init_eth(EthernetInterface* eth);

#if defined(TARGET_BYZANCE_YODAG2)
	static void		init_wifi(ESP8266* wifi);
#endif

	/** Process
     *
     * TODO add long description
     *
     * @param json_data_incomming TODO doplnit
     * @param subtopic_incomming TODO doplnit
     */
	static void		process(picojson::value& json_data_incomming, string& subtopic_incomming);

	/** TODO add brief
     *
     * TODO add long description
     *
     * @param worker_result TODO doplnit
     */
	static void 	attach_done(void (*function)(worker_result*));

	/** TODO add brief
     *
     * TODO add long description
     *
     * @param worker_result TODO doplnit
     */
	template<typename T>
	static void 	attach_done(T *object, void (T::*member)(worker_result*));
   
protected:

	static ExtMem*				_extmem;
	static EthernetInterface*	_eth;

#if defined(TARGET_BYZANCE_YODAG2)
	static ESP8266*				_wifi;
#endif

	static picojson::object*	_json_outcomming;

	static struct_config_yoda*	_config;

	static Callback<void(worker_result*)>	_req_done;

private:
    
    YODAInfo() {};
    ~YODAInfo() {};
};

#endif /* YODA_INFO_H */

#endif /* TARGETS DEFINED */
