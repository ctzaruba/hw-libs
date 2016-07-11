#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) || defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)

#ifndef _BYZANCE_PADAWAN_H
#define _BYZANCE_PADAWAN_H

#include "mbed.h"

#define BYZANCE_LIB_NAME				"LIB_PADAWANG2"
#define BYZANCE_LIB_VERSION_MAJOR		0
#define BYZANCE_LIB_VERSION_MINOR		1
#define BYZANCE_LIB_VERSION_SUBMINOR	0

#include <vector>
#include <string>

// todo: možná taky vyhodit
class ByzanceSerializer;
                                     
class Byzance {

public:

	static Byzance_Err_TypeDef connect();   

    static void digitalOutputSetValue(const char *name, bool value);
    static void analogOutputSetValue(const char *name, float value);
    static void messageOutputSetValue(const char *name, ByzanceSerializer* serializer);
    
protected:

    static void ledSysThread(void const *args);

    //static Thread *_ledSysThread;

    static PwmOut *_ledSys;
    static uint8_t _sysLedSpeed;

private:
    Byzance() {};
    ~Byzance() {};
};

#endif

#endif
