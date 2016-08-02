#if defined(TARGET_BYZANCE_YODAG2)

#ifndef _CONFIG_YODAG2_H
#define _CONFIG_YODAG2_H

#include "mbed.h"

#include "ByzanceLogger.h"
#include "MQTTClient.h"

class MQTTClient;

class ConfigYodaG2 {

public:

	static void Parse(MQTT::MessageData& md);
   
protected:


private:
    
    ConfigYodaG2() {};
    ~ConfigYodaG2() {};
};

#endif

#endif
