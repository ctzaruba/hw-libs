#if defined(TARGET_BYZANCE_YODAG2)

#ifndef _COMMANDS_YODAG2_H
#define _COMMANDS_YODAG2_H

#include "mbed.h"

#include "ByzanceLogger.h"
#include "MQTTClient.h"

class MQTTClient;

class CommandsYodaG2 {

public:

	static void Parse(MQTT::MessageData& md);
   
protected:


private:
    
    CommandsYodaG2() {};
    ~CommandsYodaG2() {};
};

#endif

#endif
