#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)

#ifndef DEVICEG2_SETTINGS_H
#define DEVICEG2_SETTINGS_H

#include "mbed.h"

#include "Byzance_DEVICEG2.h"
#include "ByzanceLogger.h"
#include "intmem_config.h"
#include "picojson.h"

typedef enum
{
	SETTINGS_OK					= 0,
	SETTINGS_GENERAL_ERROR		= 1,
	SETTINGS_UNKNOWN_SUBTOPIC 	= 2
} Settings_TypeDef;

class DeviceG2Settings {

public:

	static void init(IntMem* intmem, Sender *sender);
	static char process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming);
   
protected:

	static IntMem *_intmem;
	static Sender *_sender;

private:
    
    DeviceG2Settings() {};
    ~DeviceG2Settings() {};
};

#endif /* DEVICEG2_SETTINGS_H */

#endif
