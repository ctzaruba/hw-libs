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

	static Byzance_Err_TypeDef connect();   

    static void digital_output_set_value(const char *name, bool value);
    static void analog_output_set_value(const char *name, float value);
    static void message_output_set_value(const char *name, ByzanceSerializer* serializer);
    static void device_incomming_message(char* pcTopicName,  uint16_t usTopicLen, char* pcPayload, uint16_t usPayloadLen);
    static void device_outcomming_message(char *pcTopicName, uint16_t usTopicLen, char* pcPayload, uint16_t usPayloadLen);

    /*
     * TODO: pro Viktora
     * tato funkce je public a měla by být viditelná z pohledu uživatele
     * aby si mohl zjišťovat, jestli je připojený k yodovi
     *
     */
    static bool is_connected(void);

#if defined(TARGET_BYZANCE_BUSKITG2)
    static SerialProtocol *_pBus;	// Docasne, jinak protected
#else
    static WirelessProtocol *_pBus;	// Docasne, jinak protected
#endif

    // TODO: docasne public, pak to ale bude asi protected
    static char *_fullID;
    static Thread *_communicationThread;


protected:

    static void led_sys_thread(void const *args);
    static void CommunicationStateMachine(void const *args);

    /*
     * TODO: pro Viktora
     * sem to bude skákat, pokud se device připojí/odpojí od yody (connection true = připojeno, connection false = odpojeno)
     *
     * funkce by měla být protected, protože to slouží jenom k informování Byzance knihovny
     *
     * pokud budu chtít zjistit stav připojení z pohledu uživatele (v mainu)
     * zavolám public funkci "bool is_connected()"
     */
    static void connection_changed(bool connection);

    static Thread *_ledSysThread;

    static PwmOut *_ledSys;
    static uint8_t _sysLedSpeed;

    static bool _connected;

    //fixme static WirelessProtocol	*_pBus;

private:
    Byzance() {};
    ~Byzance() {};
};

#endif

#endif
