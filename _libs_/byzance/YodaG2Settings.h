#if defined(TARGET_BYZANCE_YODAG2)

#ifndef YODAG2_SETTINGS_H
#define YODAG2_SETTINGS_H

#include "mbed.h"

#include "Byzance_YODAG2.h"
#include "ByzanceLogger.h"
#include "MQTTClient.h"
#include "extmem_config.h"
#include "picojson.h"

class YodaG2Settings {

public:

	static void process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming);
   
protected:


private:
    
    YodaG2Settings() {};
    ~YodaG2Settings() {};
};

#endif /* YODAG2_SETTINGS_H */

#endif
