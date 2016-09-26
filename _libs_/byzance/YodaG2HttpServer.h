#if defined(TARGET_BYZANCE_YODAG2)

#ifndef YODAG2_HTTP_SERVER_H
#define YODAG2_HTTP_SERVER_H

#include "mbed.h"

#include "Byzance_YODAG2.h"
#include "ByzanceLogger.h"
#include "MQTTClient.h"
#include "extmem_config.h"

class YodaG2HttpServer {

public:

	static void init(EthernetInterface* eth);
	static void run();
	static void stop();
   
protected:

	 static EthernetInterface *_eth;

	/*
	 * Thread pointers
	 */
	static Thread *_thread_http;

	 /*
	  * Thread functions
	  */
	 static void thread_http();

private:
    
    YodaG2HttpServer() {};
    ~YodaG2HttpServer() {};
};

#endif  /* YODAG2_HTTP_SERVER_H */

#endif  /* TARGET_BYZANCE_YODAG2 */
