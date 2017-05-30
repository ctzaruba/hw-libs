#ifndef BYZANCE_WORKER_H
#define BYZANCE_WORKER_H

#include "mbed.h"
#include "byzance_debug.h"
#include "support_functions.h"
#include "MqttBuffer.h"
#include "ByzanceJson.h"
#include "ByzanceCore.h"
#include "struct_worker_result.h"

#if defined(TARGET_BYZANCE_YODAG2) || \
    defined (TARGET_BYZANCE_YODAG3E)
#include "ExtMem.h"
#include "extmem_config.h"
#include "ByzanceClient.h"
#include "YODA_Info.h"
#include "YODA_Settings.h"
#include "YODA_Commands.h"
#include "ESP8266.h"
#elif defined(TARGET_BYZANCE_BUSKITG2) || \
      defined(TARGET_BYZANCE_WRLSKITG2)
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
#include "enum_workerstate.h"

#include "enum_infostate.h"
#include "enum_settingstate.h"
#include "enum_commandstate.h"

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

		#if defined(TARGET_BYZANCE_YODAG2) || \
			defined(TARGET_BYZANCE_YODAG3E)
			static ByzanceWorker* init(ExtMem* extmem, IntMem* intmem, struct_config_yoda* config);
			static void init_eth(EthernetInterface* eth);
		#endif

		#if defined(TARGET_BYZANCE_YODAG2)
			static void init_wifi(ESP8266* wifi);
		#endif

		#if	defined(TARGET_BYZANCE_BUSKITG2) || \
			defined(TARGET_BYZANCE_WRLSKITG2)
			static ByzanceWorker* init(IntMem* intmem, Sender *sender);
		#endif

		char process(message_struct* msg_in);

		/*
		 * If worker needs attention
		 * yield must be called periodically
		 */
		void yield();

		static void attach_state_changed(void (*function)(WorkerState_t));

		template<typename T>
		static void attach_state_changed(T *object, void (T::*member)(WorkerState_t)) {
			_worker_state_changed.attach(object, member);
		}

		~ByzanceWorker(){
	        instanceFlag = false;
	    }

	protected:

		static uint32_t	send_response(uint32_t rc, picojson::object* json, string* topic);

		static bool		_create_outcomming_topic(string& in, string& out);

		static void		_request_done(worker_result* result);

		static Callback<void(WorkerState_t)> _worker_state_changed;

		static void _callback_info_state_changed(InfoState_t state);
		static void _callback_settings_state_changed(SettingsState_t state);
		static void _callback_commands_state_changed(CommandsState_t state);

		static IntMem *_intmem;

		// outcomming data
		static string 			_outcomming_topic;
		static picojson::object _outcomming_json;

		static string 			_slow_topic;
		static string 			_slow_msgid;

		#if defined(TARGET_BYZANCE_YODAG2) || \
			defined(TARGET_BYZANCE_YODAG3E)
			static ExtMem				*_extmem;
			static EthernetInterface	*_eth;
		#endif

		#if defined(TARGET_BYZANCE_YODAG2)
			static ESP8266				*_wifi;
		#endif

			static struct_config_yoda*	_config;

		#if	defined(TARGET_BYZANCE_BUSKITG2) || \
			defined(TARGET_BYZANCE_WRLSKITG2)
			static Sender 			*_sender;

			static struct_config_device*	_config;
		#endif

	private:
		static ByzanceWorker *single;
		static bool instanceFlag;

		ByzanceWorker() {};
		//~ByzanceWorker() {};
};

#endif /* BYZANCE_WORKER_H */
