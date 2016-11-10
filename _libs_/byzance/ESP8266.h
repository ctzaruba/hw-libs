#if defined(TARGET_BYZANCE_YODAG2)

#ifndef ESP8266_H
#define ESP8266_H

#include "mbed.h"

/*
#include "Byzance_YODAG2.h"
#include "ByzanceLogger.h"
#include "error_codes.h"
*/

class ESP8266{

public:

	static void	init();
   
protected:


private:
    
    ESP8266() {};
    ~ESP8266() {};
};

#endif /* ESP8266_H */

#endif /* defined(TARGET_BYZANCE_YODAG2) */
