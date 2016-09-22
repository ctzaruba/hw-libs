#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)

#ifndef DEVICEG2_COMMANDS_H
#define DEVICEG2_COMMANDS_H

#include "mbed.h"

#include "Byzance_DEVICEG2.h"
#include "ByzanceLogger.h"
#include "intmem_config.h"
#include "picojson.h"

#include "error_codes.h"

class Sender;

class DeviceG2Commands {

public:

	static void 	init(IntMem* intmem, Sender *sender);
	static uint32_t	process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming);
   
protected:

	static IntMem *_intmem;
	static Sender *_sender;

private:
    
    DeviceG2Commands() {};
    ~DeviceG2Commands() {};
};

#endif /* DEVICEG2_COMMANDS_H */

#endif
