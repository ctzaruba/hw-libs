#if defined(TARGET_BYZANCE_YODAG2) || \
    defined (TARGET_BYZANCE_YODAG3E)

#ifndef YODAG2_INFO_H
#define YODAG2_INFO_H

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

class YodaG2Info {

public:

    /** Init
     *
     * TODO add long description
     *
     * @param json_outcomming TODO doplnit
     * @param extmem TODO doplnit
     * @param eth TODO doplnit
     * @param wifi TODO doplnit
     */
	static void		init(picojson::object* json_outcomming, ExtMem *extmem, EthernetInterface* eth, ESP8266* wifi);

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

	static ExtMem				*_extmem;
	static EthernetInterface	*_eth;
	static ESP8266				*_wifi;

	static picojson::object		*_json_outcomming;

	/*
	static string	*_slow_topic;
	static string	*_slow_msgid;
	*/

	static Callback<void(worker_result*)>	_req_done;

private:
    
    YodaG2Info() {};
    ~YodaG2Info() {};
};

#endif /* YODAG2_INFO_H */

#endif /* TARGETS DEFINED */
