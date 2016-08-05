#if defined(TARGET_BYZANCE_YODAG2)

#ifndef YODAG2_INFO_H
#define YODAG2_INFO_H

#include "mbed.h"

#include "Byzance_YODAG2.h"
#include "ByzanceLogger.h"
#include "MQTTClient.h"
#include "extmem_config.h"
#include "picojson.h"

class MQTTClient;

class YodaG2Info {

public:

	static void Parse(MQTT::MessageData& md);
   
protected:


private:
    
    YodaG2Info() {};
    ~YodaG2Info() {};
};

#endif

#endif
