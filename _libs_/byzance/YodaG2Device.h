#if defined(TARGET_BYZANCE_YODAG2)

#ifndef YODAG2_DEVICE_H
#define YODAG2_DEVICE_H

#include "mbed.h"

#include "Byzance_YODAG2.h"
#include "ByzanceLogger.h"
#include "MQTTClient.h"
#include "extmem_config.h"
#include "picojson.h"

//class MQTTClient;

class YodaG2Device {

public:

	static void Parse(MQTT::MessageData& md);
   
protected:


private:
    
    YodaG2Device() {};
    ~YodaG2Device() {};
};

#endif /* YODAG2_DEVICE_H */

#endif
