#if defined(TARGET_BYZANCE_YODAG2)

#ifndef _BYZANCE_YODAG2_H
#define _BYZANCE_YODAG2_H

#include "mbed.h"

#include "ByzanceLogger.h"
#include "ByzanceDebug.h"
#include "ProtocolDefinitions.h"

#define BYZANCE_LIB_NAME				"LIB_YODAG2"
#define BYZANCE_LIB_VERSION_MAJOR		0
#define BYZANCE_LIB_VERSION_MINOR		2
#define BYZANCE_LIB_VERSION_SUBMINOR	0

#include <vector>
#include <string>

#define MQTTCLIENT_QOS1 1
#define MQTTCLIENT_QOS2 0

/*
 * zobrazovat  zprávy o MQTT typu "Rc 0 from sending packet PUBLISH dup 0, QoS 1, retained 0, packet id 14, topic xxx, payload length 55, payload ..."
 */
#define MQTT_DEBUG 1

#define DEBUG ByzanceLogger::debug
#define LOG ByzanceLogger::log
#define WARN ByzanceLogger::warning
#define ERROR ByzanceLogger::error

#include "MQTTSocket.h"
#include "MQTTClient.h"

#include "ExtMem.h"
#include "IntMem.h"
#include "extmem_config.h"
#include "intmem_config.h"
//#include "DevList.h"

#include "ProtocolBus.h"
//#include "SerialProtocol.h"
//#include "WirelessProtocol.h"

//#include "ProtocolBasePckt.h"
//#include "ProtocolBasePcktBuff.h"

#include "support_functions.h"
#include "MqttBuffer.h"

#include "picojson.h"

/*
 * TODO asi se to pak přesune do samostatné třídy
 */
typedef enum
{
	JSON_VALIDATOR_OK			= 0x00,
	JSON_VALIDATOR_INVALID		= 0x01,
	JSON_VALIDATOR_NOT_MSGID	= 0x02,
	JSON_VALIDATOR_NOT_OBJECT	= 0x03,
	JSON_VALIDATOR_OTHER		= 0x04
} JsonValidator_TypeDef;

/*
 * kolik ruznych prichozich mqtt callbacku pujde zaregistrovat do klienta
 */
#define MQTT_MAX_MESSAGE_HANDLERS 10

#define ENABLE_COMMUNICATION_THREAD_MESSAGES		1
#define ENABLE_LED_SYS 								1

/*
 * vypíše příchozí nebo odchozí json do konzole
 */
#define ENABLE_JSON_CONSOLE							1

/*
 * vypíše mqtt topic, do kterého to skočilo do konzole
 */
#define ENABLE_TOPIC_REPORTING						1

// todo: možná taky vyhodit
class ByzanceSerializer;

class SerialProtocol;
class WirelessProtocol;
class ProtocolBus;

class EthernetInterface;

class Byzance {

public:
	/*
	 * Tady se inicializuje Byzance knihovna
	 */
	static void init();

	/*
	* Tady se začne připojovat k Homerovi
	*/
	static Byzance_Err_TypeDef connect();

    static ProtocolBus			*_pBus;
    
    static void device_incomming_message(char* fullID, uint8_t* msg);

    /*
     * Objects pointers
     * TODO: zatim jsou public, aby se do nich dalo hrabat odkudkoliv
     * TODO: vyrobit třídu Context, která bude instance spravovat a vracet vždy pointer na inicializovanou věc, co potřebuju
     */
    static EthernetInterface                                                                        *_eth;
    static MQTTSocket                                                                               *_socket;
    static MQTT::Client<MQTTSocket, Countdown, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>     *_client;
    static Thread                                                                                   *_mqttThread;
    static Thread                                                                                   *_httpThread;
    static Thread                                                                                   *_ledSysThread;
    static Thread                                                                                   *_communicationThread;
    static char   	                                                                                *_macAddress;
    static char   	                                                                                *_fullID;

    static char *_normal_broker_ip;
    static int	_normal_broker_port;
    static char *_normal_broker_username;
    static char *_normal_broker_password;

    static ExtMem *_extmem;

    static PwmOut *_ledSys;
    static uint8_t _sysLedSpeed;

    //static void attach_new_device(void (*function)(char *));

    // todo: toto má přejít do Commands třídy
    static void mqtt_send_state();
    static void mqtt_send_init_state();

    /*
     * Byzance MQTT messages callbacks; TODO protected, nebo s tím něco udělat
     */
    /*
    static void mqtt_digital_inputs_message_arrived(MQTT::MessageData& md);
    static void mqtt_analog_inputs_message_arrived(MQTT::MessageData& md);
    static void mqtt_message_inputs_message_arrived(MQTT::MessageData& md);
    */

    /*
     * MQTT topic match callbacks; TODO protected, nebo s tím něco udělat
     */
    //static void mqtt_debug_arrived(MQTT::MessageData& md);
    static void mqtt_device_topic(MQTT::MessageData& md);

    static void mqtt_packet_received(MQTT::MessageData& md);

    static void mqtt_process_incomming_json(message_struct *msg);
    static void mqtt_process_incomming_data(message_struct *msg);

protected:

    /*
     * přesune se asi do samostatné třídy
     */
    static char json_validate(message_struct *msg, picojson::value& json_data_incomming);
    static void json_show(picojson::value& json);
    static void json_show(picojson::object& json);

    /*
     *	RTOS threads
     */
    static void mqtt_thread();
    static void http_thread();
    static void led_sys_thread();
    static void protocol_thread();

    static void device_outcomming_message(char* fullID, uint8_t* msg, uint32_t len);

    static void connected_device(char* fullID);


    static void callback_rx_finished(void);
    static void callback_tx_finished(void);
    static void callback_rx_long_data(void);
    static void callback_rx_long_part(void);
    static void callback_overflow(void);
    static void callback_tx_failed(void);
    static void callback_new_device_found(char * pcFullID);


private:
    /*
     * Private constructor and destructor
     */
    Byzance() {};
    ~Byzance() {};
};

#endif

#endif
