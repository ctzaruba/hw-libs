#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)

#ifndef DEVICEG2_COMMANDS_H
#define DEVICEG2_COMMANDS_H

#include "mbed.h"

#include "Byzance_DEVICEG2.h"
#include "ByzanceLogger.h"

#include "picojson.h"
#include "base64.h"
#include <math.h> // round()

class DeviceG2Commands {

public:

	static void Parse(char* message);
   
protected:


private:
    
    DeviceG2Commands() {};
    ~DeviceG2Commands() {};
};

#endif /* DEVICEG2_COMMANDS_H */

#endif
