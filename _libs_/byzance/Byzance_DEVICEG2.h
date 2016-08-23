#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)

#ifndef _BYZANCE_PADAWAN_H
#define _BYZANCE_PADAWAN_H

#include "mbed.h"
#include "ProtocolDefinitions.h"
//#include "ProtocolTimeout.h"
//#include "SerialPckt.h"
//#include "Protocol.h"
//#include "ProtocolDefinitions.h"
#include "SerialProtocol.h"
#include "ProtocolBasePckt.h"
#include "ProtocolBasePcktBuff.h"
#include "WirelessProtocol.h"

class SerialProtocol;
class WirelessProtocol;

#define BYZANCE_LIB_NAME				"LIB_DEVICEG2"
#define BYZANCE_LIB_VERSION_MAJOR		0
#define BYZANCE_LIB_VERSION_MINOR		1
#define BYZANCE_LIB_VERSION_SUBMINOR	0

#define ENABLE_LED_SYS 					1


/*
 * vypíše příchozí nebo odchozí json do konzole
 */
#define ENABLE_JSON_CONSOLE				0

#include <vector>
#include <string>

// todo: možná taky vyhodit
class ByzanceSerializer;
                                     
class Byzance {

public:

	/*
	 * Tady se inicializuje Byzance knihovna
	 */
	static void init();

	/*
	* Tady se začne připojovat k Yodovi
	*/
	static Byzance_Err_TypeDef connect();   

	static void led_sys_thread();

    static void digital_output_set_value(const char *name, bool value);
    static void analog_output_set_value(const char *name, float value);
    static void message_output_set_value(const char *name, ByzanceSerializer* serializer);
    static void device_incomming_message(char* pcTopicName,  uint16_t usTopicLen, char* pcPayload, uint16_t usPayloadLen);
    static void device_outcomming_message(char *pcTopicName, uint16_t usTopicLen, char* pcPayload, uint16_t usPayloadLen);


    /**
     * Funkce pro navazani callbacku, ktery se vyvola, kdyz device dostane prirazeno Short ID,
     * tj. callback se vyvola po dokonceni enumerace.
     */
    static void attach_connection_change(void (*function)(int16_t));

    /**
     * Funkce pro zjisteni aktualniho stavu pripojeni device k Yodovi.
     *
     * @return true - pripojeno k Yodovi (tj. device ma priraze Short ID), jinak false
     */
    static bool is_connected(void);




    // TODO: docasne public, pak to ale bude asi protected
    static char *_fullID;
    static Thread *_communicationThread;
    static uint8_t _sysLedSpeed;	// todo: protected


#if defined(TARGET_BYZANCE_BUSKITG2)
    static SerialProtocol *_pBus;	// Docasne, jinak protected
#else
    static WirelessProtocol *_pBus;	// Docasne, jinak protected
#endif



protected:

    static void communication_state_machine_thread();

    static Thread *_ledSysThread;
    static PwmOut *_ledSys;

    static bool _inited;


private:
    Byzance() {};
    ~Byzance() {};
};

#endif

#endif
