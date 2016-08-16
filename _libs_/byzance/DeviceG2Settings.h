#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)

#ifndef DEVICEG2_SETTINGS_H
#define DEVICEG2_SETTINGS_H

#include "mbed.h"

#include "Byzance_DEVICEG2.h"
#include "ByzanceLogger.h"
#include "intmem_config.h"
#include "picojson.h"

class DeviceG2Settings {

public:

	static void parse(char* topic, uint16_t topic_len, char* payload, uint16_t payload_len);
   
protected:


private:
    
    DeviceG2Settings() {};
    ~DeviceG2Settings() {};
};

#endif /* DEVICEG2_SETTINGS_H */

#endif
