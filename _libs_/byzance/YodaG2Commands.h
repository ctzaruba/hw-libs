#if defined(TARGET_BYZANCE_YODAG2)

#ifndef YODAG2_COMMANDS_H
#define YODAG2_COMMANDS_H

#include "mbed.h"

#include "Byzance_YODAG2.h"
#include "ByzanceLogger.h"
#include "MQTTClient.h"
#include "extmem_config.h"

#include "error_codes.h"

// kvuli resetartu, ktery potrebuje vyblit odpoved driv nez se restartuje
#include "ByzanceClient.h"

typedef enum
{
	COMPONENT_FIRMWARE			= 0,
	COMPONENT_BOOTLOADER		= 1,
	COMPONENT_BACKUP			= 2
} Component_TypeDef;

#include "picojson.h"
#include "base64.h"
#include <math.h> // round()

class YodaG2Commands {

public:

	static void		init(ExtMem* extmem, IntMem* intmem);
	static uint32_t	process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming);
   
protected:

	static ExtMem	*_ext_mem;
	static IntMem 	*_int_mem;

private:
    
    YodaG2Commands() {};
    ~YodaG2Commands() {};
};

#endif /* YODAG2_COMMANDS_H */

#endif
