#ifndef BYZANCE_WORKER_H
#define BYZANCE_WORKER_H

#include "mbed.h"
#include "byzance_debug.h"
#include "support_functions.h"
#include "MqttBuffer.h"
#include "ByzanceJson.h"
#include "ByzanceCore.h"
#include "WorkerThread.h"

#if defined(TARGET_BYZANCE_YODAG2)
#include "ExtMem.h"
#include "extmem_config.h"
#include "ByzanceClient.h"
#include "YodaG2Commands.h"
#include "YodaG2Settings.h"
#include "YodaG2Info.h"
#elif defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
#include "IntMem.h"
#include "Sender.h"
#include "DeviceG2Commands.h"
#include "DeviceG2Settings.h"
#include "DeviceG2Info.h"
#else
#error "Unknown target in ByzanceWorker.h"
#endif

#include "byzance_config.h"
#include "MqttBuffer.h"

#include "picojson.h"

#include "error_codes.h"

#ifndef WORKER_DEBUGGING_LEVEL
#define WORKER_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if WORKER_DEBUGGING
	#if WORKER_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define WORKER_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define WORKER_LOG(...);		{}
	#endif

	#if WORKER_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define WORKER_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define WORKER_ERROR(...);		{}
	#endif

	#if WORKER_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define WORKER_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define WORKER_WARNING(...);	{}
	#endif

	#if WORKER_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define WORKER_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define WORKER_INFO(...);	{}
	#endif

	#if WORKER_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define WORKER_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define WORKER_DEBUG(...);		{}
	#endif

	#if WORKER_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define WORKER_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define WORKER_TRACE(...);		{}
	#endif

#else
	#define WORKER_LOG(...);		{}
	#define WORKER_ERROR(...);		{}
	#define WORKER_WARNING(...);	{}
	#define WORKER_INFO(...);		{}
	#define WORKER_DEBUG(...);		{}
	#define WORKER_TRACE(...);		{}
#endif

class Sender;

class ByzanceWorker{

	public:

		#if defined(TARGET_BYZANCE_YODAG2)
			static ByzanceWorker* init(ExtMem* extmem, IntMem* intmem, EthernetInterface* eth, ESP8266* wifi);
		#elif defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
			//static void init(IntMem* intmem, Sender *sender);
			static ByzanceWorker* init(IntMem* intmem, Sender *sender);
		#else
			#error "Unknown target in ByzanceWorker.cpp"
		#endif

		char process(message_struct* msg_in);

		~ByzanceWorker(){
	        instanceFlag = false;
	    }

	protected:

		#if defined(TARGET_BYZANCE_YODAG2)
			static ExtMem				*_ext_mem;
			static IntMem				*_int_mem;
			static EthernetInterface	*_eth;
			static ESP8266				*_wifi;

			static message_struct 	msg_out;
			static string 			subtopic;
			static string 			outcomming_topic_name;

			static picojson::value 	json_data_incomming;
			static picojson::object json_object_outcomming;
		#elif defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
			static IntMem 			*_intmem;
			static Sender 			*_sender;
			static message_struct 	msg_out;
			static string 			subtopic;
			static string 			outcomming_topic_name;
			static string 			str;
			static picojson::value 	json_data_incomming;
			static picojson::object json_object_outcomming;
		#else
			#error "Unknown target in ByzanceWorker.cpp"
		#endif

	private:
		static ByzanceWorker *single;
		static bool instanceFlag;

		ByzanceWorker() {};
		//~ByzanceWorker() {};
};

#endif /* BYZANCE_WORKER_H */
