#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)

#ifndef DEVICEG2_COMMANDS_H
#define DEVICEG2_COMMANDS_H

#include "mbed.h"

#include "Byzance_DEVICEG2.h"
#include "ByzanceLogger.h"
#include "intmem_config.h"
#include "picojson.h"

class Sender;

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

class DeviceG2Commands {

public:

	static void init(IntMem* intmem, Sender *sender);
	static char process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming);
   
protected:

	static IntMem *_intmem;
	static Sender *_sender;

private:
    
    DeviceG2Commands() {};
    ~DeviceG2Commands() {};
};

#endif /* DEVICEG2_COMMANDS_H */

#endif
