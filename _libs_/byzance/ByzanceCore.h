#ifndef _BYZANCE_TMP_H
#define _BYZANCE_TMP_H

#include "mbed.h"

#include <vector>
#include <string>

typedef enum
{
	BYZANCE_OK						= 0x00,
	BYZANCE_IP_ERROR				= 0x01,
	BYZANCE_MQTT_CONNECTION_ERROR	= 0x02,
	BYZANCE_MQTT_SUBSCRIBE_ERROR	= 0x03,
	BYZANCE_SYNTAX_ERROR			= 0x04
} Byzance_Err_TypeDef;

#define BYZANCE_NAME				"CORE"
#define BYZANCE_VERSION_MAJOR		0
#define BYZANCE_VERSION_MINOR		1
#define BYZANCE_VERSION_SUBMINOR	1

class ByzanceDigitalInputRegistration;
class ByzanceAnalogInputRegistration;
class ByzanceMessageInputRegistration;
class ByzanceSerializer;

class ByzanceCore {

public:
  
    static void add_digital_input_registration(ByzanceDigitalInputRegistration *registration);
    static void add_analog_input_registration(ByzanceAnalogInputRegistration *registration);  
    static void add_message_input_registration(ByzanceMessageInputRegistration *registration);
    
    static std::vector<ByzanceDigitalInputRegistration>                                                  *_digitalInputs;
    static std::vector<ByzanceAnalogInputRegistration>                                                   *_analogInputs;
    static std::vector<ByzanceMessageInputRegistration>                                                  *_messageInputs;

    static int get_subtopic(std::string topic, char* subtopic, uint8_t level);
    static std::vector<int> find_location(std::string sample, char c);

protected:

private:
    ByzanceCore() {};
    ~ByzanceCore() {};
};

#endif
