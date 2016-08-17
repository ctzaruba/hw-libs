#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)

#ifndef DEVICEG2_INFO_H
#define DEVICEG2_INFO_H

#include "mbed.h"

#include "Byzance_DEVICEG2.h"
#include "ByzanceLogger.h"
#include "intmem_config.h"
#include "picojson.h"

class DeviceG2Info {

public:

	static void process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming);
   
protected:


private:
    
    DeviceG2Info() {};
    ~DeviceG2Info() {};
};

#endif /* DEVICEG2_INFO_H */

#endif
