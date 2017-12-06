#ifndef BYZANCE_WORKER_H
#define BYZANCE_WORKER_H

#include "mbed.h"
#include "byzance_debug.h"
#include "support_functions.h"
#include "MqttBuffer.h"
#include "ByzanceJson.h"
#include "ByzanceCore.h"
#include "struct_worker_result.h"

#include "ExtMem.h"
#include "extmem_config.h"
#include "ByzanceClient.h"
#include "MQTTInfo.h"
#include "MQTTSettings.h"
#include "MQTTCommands.h"

#include "byzance_config.h"
#include "MqttBuffer.h"

#include "picojson.h"

#include "error_codes.h"
#include "enum_workerstate.h"

#include "enum_infostate.h"
#include "enum_settingstate.h"
#include "ErrorResolver.h"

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

/**
* \class ByzanceWorker
* \brief brief TO DO 
*
* Description TO DO
*/
class ByzanceWorker{

	public:
		
		/**
		* init
		*
		* \param
		* \param 
		* \return
		*/
		static ByzanceWorker* init(ExtMem* extmem, IntMem* intmem);
		
		/**
		* init_itf
		*
		* \param
		* \param 
		* \return
		*/
		static void init_itf(NetworkInterface* itf);

		/**
		* process
		*
		* \param
		* \param 
		* \return
		*/
		char process(message_struct* msg_in);

		
		/**
		* If worker needs attention
		* yield must be called periodically
		*
		* \param
		* \param 
		* \return
		*/
		void yield();

		~ByzanceWorker(){
	        instanceFlag = false;
	    }

	protected:
		
		/**
		* send_response
		*
		* \param
		* \param 
		* \return
		*/
		static uint32_t	send_response(uint32_t rc, picojson::object* json, string* topic);

		/**
		* _create_outcomming_topic
		*
		* \param
		* \param 
		* \return
		*/
		static bool		_create_outcomming_topic(string& in, string& out);

		/**
		* _request_done
		*
		* \param
		* \param 
		* \return
		*/
		static void		_request_done(worker_result* result);

		static IntMem *_intmem;

		// outcomming data
		static string 			_outcomming_topic;
		static picojson::object _outcomming_json;

		static ExtMem				*_extmem;
		static NetworkInterface		*_itf;

	private:
		static ByzanceWorker *single;
		static bool instanceFlag;
		
	    static MsgIdBuffer*		_ids;
	    static ErrorResolver*	_resolver;
		
		ByzanceWorker() {};
		//~ByzanceWorker() {};
};

#endif /* BYZANCE_WORKER_H */
