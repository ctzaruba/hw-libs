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
  
		static void init(ExtMem* extmem);
		static char process(message_struct msg_in);

	protected:

		static ExtMem *_extmem;

	private:

		ByzanceWorker() {};
		~ByzanceWorker() {};
};

#endif

#endif /* BYZANCE_WORKER_H */
