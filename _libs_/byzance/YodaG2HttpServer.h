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

	static void run();
   
protected:


private:
    
    YodaG2HttpServer() {};
    ~YodaG2HttpServer() {};
};

#endif  /* YODAG2_HTTP_SERVER_H */

#endif  /* TARGET_BYZANCE_YODAG2 */
