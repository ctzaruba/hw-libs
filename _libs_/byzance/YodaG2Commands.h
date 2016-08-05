#if defined(TARGET_BYZANCE_YODAG2)

#ifndef YODAG2_COMMANDS_H
#define YODAG2_COMMANDS_H

#include "mbed.h"

#include "Byzance_YODAG2.h"
#include "ByzanceLogger.h"
#include "MQTTClient.h"
#include "extmem_config.h"

class MQTTClient;

class YodaG2Commands {

public:

	static void Parse(MQTT::MessageData& md);
   
protected:


private:
    
    YodaG2Commands() {};
    ~YodaG2Commands() {};
};

#endif /* YODAG2_COMMANDS_H */

#endif
