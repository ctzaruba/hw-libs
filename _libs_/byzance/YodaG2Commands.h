#if defined(TARGET_BYZANCE_YODAG2)

#ifndef YODAG2_COMMANDS_H
#define YODAG2_COMMANDS_H

#include "mbed.h"

#include "Byzance_YODAG2.h"
#include "ByzanceLogger.h"
#include "MQTTClient.h"
#include "extmem_config.h"

// kvuli resetartu, ktery potrebuje vyblit odpoved driv nez se restartuje
#include "ByzanceClient.h"

typedef enum
{
	COMPONENT_UNKNOWN			= 0,
	COMPONENT_YODA_FIRMWARE		= 1,
	COMPONENT_YODA_BOOTLOADER	= 2,
	COMPONENT_YODA_BACKUP		= 3,
	COMPONENT_DEVICE_FIRMWARE	= 4,
	COMPONENT_DEVICE_BOOTLOADER	= 5
} Component_TypeDef;

typedef enum
{
	COMMAND_OK					= 0,
	COMMAND_GENERAL_ERROR		= 1,
	COMMAND_UNKNOWN_COMPONENT 	= 2,
	COMMAND_UNKNOWN_SUBTOPIC 	= 3,
	COMMAND_UNKNOWN_FULLID	 	= 4,
	COMMAND_UNKNOWN_SHORTID	 	= 5,
	COMMAND_MISSING_LABEL	 	= 6,
	COMMAND_CRC_ERROR		 	= 7,
	COMMAND_ADD_FAILED		 	= 8,
	COMMAND_REMOVE_FAILED		= 9
} Commands_TypeDef;

#include "picojson.h"
#include "base64.h"
#include <math.h> // round()

class YodaG2Commands {

public:

	static void	init(ExtMem *extmem, DevList *devlist);
	static char	process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming);
   
protected:

	static ExtMem	*_extmem;
	static DevList	*_devlist;

private:
    
    YodaG2Commands() {};
    ~YodaG2Commands() {};
};

#endif /* YODAG2_COMMANDS_H */

#endif
