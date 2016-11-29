#ifndef BYZANCE_WORKER_H
#define BYZANCE_WORKER_H

#include "mbed.h"
#include "ByzanceLogger.h"
#include "support_functions.h"
#include "MqttBuffer.h"
#include "ByzanceJson.h"
#include "ByzanceCore.h"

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


class Sender;

class ByzanceWorker{

	public:

		#if defined(TARGET_BYZANCE_YODAG2)
			static ByzanceWorker* init(ExtMem* ext_mem, IntMem *int_mem);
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
			static ExtMem			*_ext_mem;
			static IntMem			*_int_mem;
			static message_struct 	msg_out;
			static string 			subtopic;
			static string 			outcomming_topic_name;
			//static string 			str;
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
