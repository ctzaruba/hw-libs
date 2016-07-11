#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)

#ifndef _BYZANCE_YODA_H
#define _BYZANCE_YODA_H

#include "mbed.h"

#define BYZANCE_VERSION_MAJOR		0
#define BYZANCE_VERSION_MINOR		1
#define BYZANCE_VERSION_SUBMINOR	0

#include <vector>
#include <string>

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

// todo: možná taky vyhodit
class ByzanceSerializer;

class Byzance {

public:

	static Byzance_Err_TypeDef connect();            
   
    static void digitalOutputSetValue(const char *name, bool value);   
    static void analogOutputSetValue(const char *name, float value);
    static void messageOutputSetValue(const char *name, ByzanceSerializer* serializer);
    
protected:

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

    static MQTTEthernet                                                                             *_ipstack;
    static MQTT::Client<MQTTEthernet, Countdown, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>   *_client; 
    static Thread                                                                                   *_mqttThread;
    static Thread                                                                                   *_httpThread;
    static Thread                                                                                   *_ledSysThread;
    static char   	                                                                                 *_macAddress;

    static ExtMem *_extmem;

    static PwmOut *_ledSys;
    static uint8_t _sysLedSpeed;

private:
    Byzance() {};
    ~Byzance() {};
};

#endif

#endif
