#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)

#ifndef _BYZANCE_PADAWAN_H
#define _BYZANCE_PADAWAN_H

#include "mbed.h"
#include "ProtocolDefinitions.h"
#include "ProtocolBus.h"
#include "MqttBuffer.h"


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
class ProtocolBus;
                                     
class Byzance {

public:
	static void init();
	static Byzance_Err_TypeDef connect();   

	static void led_sys_thread();
	static void protocol_thread();

    static void digital_output_set_value(const char *name, bool value);
    static void analog_output_set_value(const char *name, float value);
    static void message_output_set_value(const char *name, ByzanceSerializer* serializer);
    static void device_incomming_message(char* pcTopicName,  uint16_t usTopicLen, char* pcPayload, uint16_t usPayloadLen);
    static void device_outcomming_message(char *pcTopicName, uint16_t usTopicLen, char* pcPayload, uint16_t usPayloadLen);

    static void attach_connection_change(void (*function)(int16_t));
    static bool is_connected(void);

    // TODO: docasne public, pak to ale bude asi protected
    static char 						*_fullID;

    static uint8_t 						_sysLedSpeed;
    static ProtocolBus 					*_pBus;

protected:
    static Thread 						*_ledSysThread;
    static Thread 						*_communicationThread;
    static PwmOut 						*_ledSys;
    static bool 						_inited;

    /*
     * Příchozí a odchozí buffery pro Viktorův protokol
     */
    static MqttBuffer *_incomming_protocol_buffer;
    static MqttBuffer *_outcomming_protocol_buffer;

    static void callback_rx_finished(void);
    static void callback_tx_finished(void);
    static void callback_rx_long_data(void);
    static void callback_rx_long_part(void);
    static void callback_overflow(void);
    static void callback_tx_failed(void);
    static void callback_connection_change(int16_t value);



private:
    Byzance() {};
    ~Byzance() {};
};

#endif

#endif
