#ifndef _BYZANCE_CORE_H
#define _BYZANCE_CORE_H

#include "mbed.h"
#include "rtos.h"

#include "ByzanceAnalogInputRegistration.h"
#include "ByzanceDigitalInputRegistration.h"
#include "ByzanceMessageInputRegistration.h"

#include "ByzanceSerializer.h"
#include "ByzanceParser.h"
#include "macros_byzance.h"

#include "byzance_config.h"

#include "MqttBuffer.h"
#include "BinManager.h"
#include "Watchdog.h"

#include <vector>
#include <string>

/*
 * TODO předělat
 */
typedef enum
{
	BYZANCE_OK						= 0x00, // vsechno v pohode
	BYZANCE_IP_ERROR				= 0x01, // nepodarilo se pripojit k TCP/IP socketu brokeru
	BYZANCE_MQTT_CONNECTION_ERROR	= 0x02, // nepodarilo se neco s MQTT brokerem
	BYZANCE_MQTT_SUBSCRIBE_ERROR	= 0x03, // nepodril se subscribe na nektery topic
	BYZANCE_MQTT_CREDENTIAL_ERROR	= 0x04, // chybne uzivatelske udaje MQTT brokeru
	BYZANCE_LINKED_DOWN				= 0x05, // chybne uzivatelske udaje MQTT brokeru
	BYZANCE_INVALID_INTERFACE		= 0x06, // interface je neco jineho, nez wifi nebo ethernet
	BYZANCE_GENERAL_ERROR			= 0xFF	// vseobecna chyba syntaxe
} Byzance_Err_TypeDef;

class ByzanceDigitalInputRegistration;
class ByzanceAnalogInputRegistration;
class ByzanceMessageInputRegistration;
class ByzanceSerializer;

/**
* \class ByzanceCore
* \brief TO DO.
*
* Description TO DO
*/
class ByzanceCore {
public:

	/**
	 * Outputs functions
	 */
    static int	digital_output_set_value(const char *name, bool value);
    static int	analog_output_set_value(const char *name, float value);
    static int	message_output_set_value(const char *name, ByzanceSerializer* serializer);

    /**
     * When shit happens
     * TO DO
	 */
    static void catastropic_failure(int code = 0);

    /**
     * Byzance registrations
     */
    static void add_digital_input_registration(ByzanceDigitalInputRegistration *registration);
	
	/**
     * Byzance registrations
     */
    static void add_analog_input_registration(ByzanceAnalogInputRegistration *registration);  
    
	/**
     * Byzance registrations
     */
	static void add_message_input_registration(ByzanceMessageInputRegistration *registration);
    
    /*
     * Byzance vectors
     */
    static std::vector<ByzanceDigitalInputRegistration>                                                  *_digitalInputs;
    static std::vector<ByzanceAnalogInputRegistration>                                                   *_analogInputs;
    static std::vector<ByzanceMessageInputRegistration>                                                  *_messageInputs;

protected:

private:
	/**
	* TO DO
	*/
    ByzanceCore() {};
    ~ByzanceCore() {};
};

#endif /* _BYZANCE_CORE_H */
