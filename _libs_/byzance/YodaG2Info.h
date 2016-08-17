#if defined(TARGET_BYZANCE_YODAG2)

#ifndef YODAG2_INFO_H
#define YODAG2_INFO_H

#include "mbed.h"

#include "Byzance_YODAG2.h"
#include "ByzanceLogger.h"
#include "MQTTClient.h"
#include "extmem_config.h"
#include "picojson.h"

class YodaG2Info {

public:

	static void process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming);
   
protected:


private:
    
    YodaG2Info() {};
    ~YodaG2Info() {};
};

#endif

#endif
