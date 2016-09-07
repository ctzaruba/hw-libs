#ifndef _BYZANCE_TMP_H
#define _BYZANCE_TMP_H

#include "mbed.h"

#include <vector>
#include <string>

#include "MqttBuffer.h"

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
	BYZANCE_SYNTAX_ERROR			= 0x06	// vseobecna chyba syntaxe
} Byzance_Err_TypeDef;

#define BYZANCE_NAME				"CORE"
#define BYZANCE_VERSION_MAJOR		0
#define BYZANCE_VERSION_MINOR		1
#define BYZANCE_VERSION_SUBMINOR	2

class ByzanceDigitalInputRegistration;
class ByzanceAnalogInputRegistration;
class ByzanceMessageInputRegistration;
class ByzanceSerializer;

class ByzanceCore {

public:

	/*
	 * Outputs functions
	 * TODO: musí toto být public?
	 */
    static void digital_output_set_value(const char *name, bool value);
    static void analog_output_set_value(const char *name, float value);
    static void message_output_set_value(const char *name, ByzanceSerializer* serializer);
  
    /*
     * TODO: musí toto být public?
     */
    static void add_digital_input_registration(ByzanceDigitalInputRegistration *registration);
    static void add_analog_input_registration(ByzanceAnalogInputRegistration *registration);  
    static void add_message_input_registration(ByzanceMessageInputRegistration *registration);
    
    /*
     * TODO: musí toto být public?
     */
    static std::vector<ByzanceDigitalInputRegistration>                                                  *_digitalInputs;
    static std::vector<ByzanceAnalogInputRegistration>                                                   *_analogInputs;
    static std::vector<ByzanceMessageInputRegistration>                                                  *_messageInputs;

	#if defined(TARGET_BYZANCE_YODAG2)
    static MqttBuffer *_incomming_mqtt_buffer;
    static MqttBuffer *_outcomming_mqtt_buffer;
	#endif

protected:

private:
    ByzanceCore() {};
    ~ByzanceCore() {};
};

#endif
