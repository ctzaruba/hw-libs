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

#define DEBUG BYZANCE_DEBUG
#define LOG BYZANCE_DEBUG
#define WARN BYZANCE_DEBUG
#define ERROR BYZANCE_DEBUG

#define MQTTCLIENT_QOS1 1
#define MQTTCLIENT_QOS2 0


#define MQTT_MAX_TOPIC_SIZE		128
#define MQTT_MAX_PAYLOAD_SIZE	256
#define MQTT_MAX_PACKET_SIZE 	MQTT_MAX_TOPIC_SIZE + MQTT_MAX_PAYLOAD_SIZE + 10

#define MQTT_MAX_MESSAGE_HANDLERS 10

class ByzanceDigitalInputRegistration;
class ByzanceAnalogInputRegistration;
class ByzanceMessageInputRegistration;
class ByzanceSerializer;

class ByzanceCore {

public:
  
    static void addDigitalInputRegistration(ByzanceDigitalInputRegistration *registration);
    static void addAnalogInputRegistration(ByzanceAnalogInputRegistration *registration);  
    static void addMessageInputRegistration(ByzanceMessageInputRegistration *registration);
    
    static std::vector<ByzanceDigitalInputRegistration>                                                  *_digitalInputs;
    static std::vector<ByzanceAnalogInputRegistration>                                                   *_analogInputs;
    static std::vector<ByzanceMessageInputRegistration>                                                  *_messageInputs;

    static int getSubtopic(std::string topic, char* subtopic, uint8_t level);
    static std::vector<int> findLocation(std::string sample, char c);

protected:

private:
    ByzanceCore() {};
    ~ByzanceCore() {};
};

#endif
