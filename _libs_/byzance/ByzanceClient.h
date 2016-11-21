#ifndef BYZANCE_CLIENT_H_
#define BYZANCE_CLIENT_H_

#if defined(TARGET_BYZANCE_YODAG2)

#include "mbed.h"

#include "ByzanceLogger.h"
#include "support_functions.h"

#include "ExtMem.h"
#include "extmem_config.h"

#include "byzance_config.h"

#include "MQTTEthSocket.h"
#include "MQTTWifiSocket.h"

#include "MQTTClient.h"

#include "MqttBuffer.h"
#include "picojson.h"
#include "ESP8266.h"

class ByzanceClient {

	public:

		/*
		 * Initialize static class
		 */
		static void init(ExtMem* extmem, char* client_id, EthernetInterface* eth);
		static void init_eth(EthernetInterface* eth);
		static void init_wifi(ESP8266* wifi);
		static void set_netsource(Netsource_t source);

		/*
		 * Run or stop MQTT client
		 */
		static void run();
		static void stop();

		/*
		 * Determine if the client is connected
		 */
		static bool is_connected();

		/*
		 * Send message to Homer
		 */
		static char send_yoda_message(message_struct* ms);
		static char send_device_message(message_struct* ms);

		/*
		 * Receive message from Homer
		 */
	    static char get_yoda_message(message_struct* ms);
	    static char get_device_message(message_struct* ms);

	    /*
	     * Report to broker that client is ready
	     */
	    static void report_new_connection();

	    /*
	     * Callback attach
	     */
	    static void attach_buffer_overflow(void (*function)(uint32_t));
	    template<typename T>

	    static void attach_buffer_overflow(T *object, void (T::*member)(uint32_t)) {
	  	  _buffer_overflow_function_pointer.attach(object, member);
	    }

	    /*
	     * Stack getters
	     */
	    static uint32_t get_stack_size(void);
	    static uint32_t get_free_stack(void);
	    static uint32_t get_used_stack(void);
	    static uint32_t get_max_stack(void);

	protected:

	    /*
	     * pointer na fyzickou vrstvu ETH nebo WIFI
	     */
	    static EthernetInterface	*_eth;
	    static ESP8266				*_wifi;
		static Netsource_t			 _netsource;

	    /*
	     * pointer na socket vytvoreny nad ETH nebo WIFI
	     */
	    static MQTTSocket			*_mqttsocket;
	    //static MQTTWifiSocket		*_wifisocket;

	    /*
	     * samotny MQTT klient
	     */
	    static MQTT::Client<MQTTSocket, Countdown, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>    *_client;

	    /*
	     * Thread pointers
	     */
	    static Thread *_thread_connection;

		static char *_normal_broker_hostname;
		static int	_normal_broker_port;
		static char *_backup_broker_hostname;
		static int	_backup_broker_port;
		static char *_normal_broker_username;
		static char *_normal_broker_password;
		static char *_backup_broker_username;
		static char *_backup_broker_password;

	    static char *_macAddress;
		static ExtMem *_extmem;
		static bool _connected;
		static char *_client_id;
		static bool _subscribed;

	    static MqttBuffer *_buffer_yoda_incomming;
	    static MqttBuffer *_buffer_yoda_outcomming;
	    static MqttBuffer *_buffer_device_incomming;
	    static MqttBuffer *_buffer_device_outcomming;

		static void subscribe();

		/*
		 * Thread functions
		 */
		static void thread_connection();

		static void send();

		/*
		 * PAHO callbacks registered in subscribe
		 */
	    static void mqtt_packet_device(MQTT::MessageData& md);
	    static void mqtt_packet_yoda(MQTT::MessageData& md);

	    static Callback<void(uint32_t)> _buffer_overflow_function_pointer;

	private:

		ByzanceClient() {};
		~ByzanceClient() {};
};

#endif

#endif /* BYZANCE_CLIENT_H_ */
