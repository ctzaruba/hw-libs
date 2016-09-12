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
#elif defined (TARGET_BYZANCE_BUSKITG2)
#include "IntMem.h"
#include "Sender.h"
#include "DeviceG2Commands.h"
#include "DeviceG2Settings.h"
#include "DeviceG2Info.h"
#elif defined (TARGET_BYZANCE_WRLSKITG2)
#include "IntMem.h"
#include "Sender.h"
#include "DeviceG2Commands.h"
#include "DeviceG2Settings.h"
#include "DeviceG2Info.h"
#else
#error "Unknown target in ByzanceWorker.h"
#endif

#include "ByzanceConfig.h"
#include "MqttBuffer.h"

#include "picojson.h"


class Sender;

class ByzanceWorker{

	public:

		#if defined(TARGET_BYZANCE_YODAG2)
			static void init(ExtMem* extmem);
		#elif defined (TARGET_BYZANCE_BUSKITG2)
			static void init(IntMem* intmem, Sender *sender);
		#elif defined (TARGET_BYZANCE_WRLSKITG2)
			static void init(IntMem* intmem, Sender *sender);
		#else
			#error "Unknown target in ByzanceWorker.cpp"
		#endif

		static char process(message_struct* msg_in);

	protected:

		#if defined(TARGET_BYZANCE_YODAG2)
			static ExtMem *_extmem;
		#elif defined (TARGET_BYZANCE_BUSKITG2)
			static IntMem *_intmem;
			static Sender *_sender;
		#elif defined (TARGET_BYZANCE_WRLSKITG2)
			static IntMem *_intmem;
			static Sender *_sender;
		#else
			#error "Unknown target in ByzanceWorker.cpp"
		#endif

	private:

		ByzanceWorker() {};
		~ByzanceWorker() {};
};

#endif /* BYZANCE_WORKER_H */
