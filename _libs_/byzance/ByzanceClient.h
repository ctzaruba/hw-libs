#ifndef BYZANCE_CLIENT_H_
#define BYZANCE_CLIENT_H_

#if defined(TARGET_BYZANCE_YODAG2)

/*
 * Nastavení topiců, do kterých se subscribuje klient
 */
#define CLIENT_PREFIX			(const char*)"yoda_"
#define CLIENT_TOPIC_DIGITAL 	(const char*)"/digital_in/#"
#define CLIENT_TOPIC_ANALOG 	(const char*)"/analog_in/#"
#define CLIENT_TOPIC_MESSAGE	(const char*)"/message_in/#"
#define CLIENT_TOPIC_COMMAND	(const char*)"/command_in/#"
#define CLIENT_TOPIC_SETTINGS	(const char*)"/settings_in/+"
#define CLIENT_TOPIC_INFO		(const char*)"/info_in/+"
#define CLIENT_TOPIC_DEBUG		(const char*)"/debug_in/#"
#define CLIENT_TOPIC_DEVICE		(const char*)"/device_in/#"

#include "mbed.h"

#include "byzance_debug.h"
#include "support_functions.h"

#include "ExtMem.h"
#include "extmem_config.h"

#include "byzance_config.h"

#include "MQTTSocket.h"
#include "MQTTClient.h"

#include "MqttBuffer.h"
#include "picojson.h"
#include "ESP8266.h"
#include "mqtt_struct.h"

#ifndef CLIENT_DEBUGGING_LEVEL
#define CLIENT_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if CLIENT_DEBUGGING
	#if CLIENT_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define CLIENT_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define CLIENT_LOG(...);		{}
	#endif

	#if CLIENT_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define CLIENT_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define CLIENT_ERROR(...);		{}
	#endif

	#if CLIENT_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define CLIENT_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define CLIENT_WARNING(...);	{}
	#endif

	#if CLIENT_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define CLIENT_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define CLIENT_INFO(...);	{}
	#endif

	#if CLIENT_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define CLIENT_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define CLIENT_DEBUG(...);		{}
	#endif

	#if CLIENT_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define CLIENT_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define CLIENT_TRACE(...);		{}
	#endif

#else
	#define CLIENT_LOG(...);		{}
	#define CLIENT_ERROR(...);		{}
	#define CLIENT_WARNING(...);	{}
	#define CLIENT_INFO(...);		{}
	#define CLIENT_DEBUG(...);		{}
	#define CLIENT_TRACE(...);		{}
#endif

class ByzanceClient {

	public:

		/*
		 * Initialize static class
		 */
		static void init(ExtMem* extmem, char* client_id);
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
		static char send_yoda_message(message_struct* ms, uint32_t timeout = 10);
		static char send_device_message(message_struct* ms, uint32_t timeout = 10);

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

	    /*
	     * samotny MQTT klient
	     */
	    static MQTT::Client<MQTTSocket, Countdown, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>    *_client;

	    /*
	     * Thread pointers
	     */
	    static Thread *_thread_connection;

	    /*
	     * Broker informations
	     */
		static char *_broker_hostname;
		static int	_broker_port;
		static char *_broker_username;
		static char *_broker_password;

		static ExtMem *_extmem;
		static bool _client_connected;
		static char *_client_id;
		static bool _client_subscribed;

	    static MqttBuffer *_buffer_yoda_incomming;
	    static MqttBuffer *_buffer_yoda_outcomming;
	    static MqttBuffer *_buffer_device_incomming;
	    static MqttBuffer *_buffer_device_outcomming;

	    static char *_topics[10];

		static int subscribe_all(uint32_t retry, uint32_t timeout);

		/*
		 * Thread functions
		 */
		static void thread_connection();

		static int send(uint32_t retry, uint32_t timeout);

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
