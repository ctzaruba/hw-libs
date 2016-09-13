#if defined(TARGET_BYZANCE_YODAG2)

#ifndef YODAG2_INFO_H
#define YODAG2_INFO_H

#include "mbed.h"

#include "Byzance_YODAG2.h"
#include "ByzanceLogger.h"
#include "MQTTClient.h"
#include "extmem_config.h"
#include "picojson.h"

typedef enum
{
	INFO_OK					= 0,
	INFO_GENERAL_ERROR		= 1,
	INFO_UNKNOWN_SUBTOPIC 	= 2
} Info_TypeDef;

class YodaG2Info {

public:

	static void	init(ExtMem *extmem, DevList *devlist);
	static char process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming);
   
protected:

	static ExtMem	*_extmem;
	static DevList	*_devlist;

private:
    
    YodaG2Info() {};
    ~YodaG2Info() {};
};

#endif

#endif
