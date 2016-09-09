#ifndef BYZANCE_WORKER_H
#define BYZANCE_WORKER_H

#if defined(TARGET_BYZANCE_YODAG2)

#include "mbed.h"
#include "ExtMem.h"

#include "MQTTSocket.h"
#include "MQTTClient.h"

#include "ByzanceConfig.h"
#include "MqttBuffer.h"

#include "picojson.h"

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
  
		static char process(message_struct msg_in);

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

#endif

#endif /* BYZANCE_WORKER_H */
