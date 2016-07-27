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

    static void digital_output_set_value(const char *name, bool value);
    static void analog_output_set_value(const char *name, float value);
    static void message_output_set_value(const char *name, ByzanceSerializer* serializer);
    
protected:

    static void led_sys_thread(void const *args);

    //static Thread *_ledSysThread;

    static PwmOut *_ledSys;
    static uint8_t _sysLedSpeed;

    static SerialProtocol *_pBus1;

private:
    Byzance() {};
    ~Byzance() {};
};

#endif

#endif
