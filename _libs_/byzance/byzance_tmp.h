#ifndef _BYZANCE_TMP_H
#define _BYZANCE_TMP_H

#include "mbed.h"

#define BYZANCE_VERSION_MAJOR		0
#define BYZANCE_VERSION_MINOR		1
#define BYZANCE_VERSION_SUBMINOR	0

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

#include "MQTTEthernet.h"
#include "MQTTClient.h"

#include "extmem.h"

#define MQTT_MAX_TOPIC_SIZE		128
#define MQTT_MAX_PAYLOAD_SIZE	256
#define MQTT_MAX_PACKET_SIZE 	MQTT_MAX_TOPIC_SIZE + MQTT_MAX_PAYLOAD_SIZE + 10

#define MQTT_MAX_MESSAGE_HANDLERS 10

class ByzanceDigitalInputRegistration;
class ByzanceAnalogInputRegistration;
class ByzanceMessageInputRegistration;
class ByzanceSerializer;


class Byzance {

public:

	static Byzance_Err_TypeDef connect();

    static void addDigitalInputRegistration(ByzanceDigitalInputRegistration *registration);
    static void digitalOutputSetValue(const char *name, bool value);

    static void addAnalogInputRegistration(ByzanceAnalogInputRegistration *registration);
    static void analogOutputSetValue(const char *name, float value);

    static void addMessageInputRegistration(ByzanceMessageInputRegistration *registration);
    static void messageOutputSetValue(const char *name, ByzanceSerializer* serializer);
protected:

    static int getSubtopic(std::string topic, char* subtopic, uint8_t level);
    static std::vector<int> findLocation(std::string sample, char c);

    static void mqttSendState();
    static void mqttSendInitState();

    static void mqttThread(void const *args);
    static void httpThread(void const *args);
    static void ledSysThread(void const *args);

    /*
     * Byzance MQTT messages callbacks
     */
    static void mqttDigitalInputsMessageArrived(MQTT::MessageData& md);
    static void mqttAnalogInputsMessageArrived(MQTT::MessageData& md);
    static void mqttMessageInputsMessageArrived(MQTT::MessageData& md);

    /*
     * MQTT topic match callbacks
     */
    static void mqttCommandsArrived(MQTT::MessageData& md);
    static void mqttConfigArrived(MQTT::MessageData& md);

    static std::vector<ByzanceDigitalInputRegistration>                                                  *_digitalInputs;
    static std::vector<ByzanceAnalogInputRegistration>                                                   *_analogInputs;
    static std::vector<ByzanceMessageInputRegistration>                                                  *_messageInputs;
    static MQTTEthernet                                                                             *_ipstack;
    static MQTT::Client<MQTTEthernet, Countdown, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>   *_client; 
    static Thread                                                                                   *_mqttThread;
    static Thread                                                                                   *_httpThread;
    static Thread                                                                                   *_ledSysThread;
    static char   	                                                                                 *_macAddress;

    static ExtMem	                                                     *_extmem;

    static PwmOut *_ledSys;

    static uint8_t _sysLedSpeed;

private:
    Byzance() {};
    ~Byzance() {};
};

#endif
