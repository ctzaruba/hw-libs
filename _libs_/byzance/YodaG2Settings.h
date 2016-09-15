#if defined(TARGET_BYZANCE_YODAG2)

#ifndef YODAG2_SETTINGS_H
#define YODAG2_SETTINGS_H

#include "mbed.h"

#include "Byzance_YODAG2.h"
#include "ByzanceLogger.h"
#include "MQTTClient.h"
#include "extmem_config.h"
#include "picojson.h"

#include <stdlib.h> /* strtol */

typedef enum
{
	SETTINGS_OK					= 0,
	SETTINGS_GENERAL_ERROR		= 1,
	SETTINGS_HOSTNAME_ERROR		= 2,
	SETTINGS_UNKNOWN_SUBTOPIC 	= 3
} Settings_TypeDef;

class YodaG2Settings {

public:

	static void	init(ExtMem *extmem);
	static char process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming);
   
protected:

	static ExtMem	*_extmem;

private:
    
    YodaG2Settings() {};
    ~YodaG2Settings() {};
};

#endif /* YODAG2_SETTINGS_H */

#endif
