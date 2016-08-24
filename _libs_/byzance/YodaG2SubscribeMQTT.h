#if defined(TARGET_BYZANCE_YODAG2)

#ifndef YODAG2_SUBSCRIBE_MQTT_H
#define YODAG2_SUBSCRIBE_MQTT_H

#include "mbed.h"

#include "Byzance_YODAG2.h"
#include "ByzanceLogger.h"
#include "MQTTClient.h"
#include "extmem_config.h"

class YodaG2SubscribeMQTT {

public:

	static void subscribe();
   
protected:


private:
    
    YodaG2SubscribeMQTT() {};
    ~YodaG2SubscribeMQTT() {};
};

#endif  /* YODAG2_SUBSCRIBE_MQTT_H */

#endif  /* TARGET_BYZANCE_YODAG2 */
