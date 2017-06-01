#ifndef BYZANCE_CLIENT_H_
#define BYZANCE_CLIENT_H_

#if defined(TARGET_BYZANCE_YODAG2) || \
    defined (TARGET_BYZANCE_YODAG3E)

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
#include "struct_mqtt.h"
#include "struct_wifi_credentials.h"

#include "ByzanceClientRoutines.h"
#include "Countdown.h"
#include "enum_netsource.h"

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

/*
 * CONNECTION TYPE
 */
typedef enum
{
	CLIENT_CONNECTION_NORMAL	= 0x00,
	CLIENT_CONNECTION_BACKUP	= 0x01
} Connection_t;

/*
 * SOURCE TYPE
 */
typedef enum
{
	DEVTYPE_YODA		= 0x00,
	DEVTYPE_DEVICE		= 0x01
} DevType_t;

class ByzanceClient {

	public:

		/*
		 * Initialize static class
		 */
		static void init(ExtMem* extmem, char* client_id);
		static void init_eth(EthernetInterface* eth);

#if defined(TARGET_BYZANCE_YODAG2)
		static void init_wifi(ESP8266* wifi);
#endif

		static void set_netsource(Netsource_t source);

		static void connect(struct_mqtt *connection);
		static void disconnect();
		static void stop();

		/*
		 * Determine if the client is connected
		 */
		static bool is_connected();

		/*
		 * Send message to Homer
		 */
		static char send_message(DevType_t dev, message_struct* ms, uint32_t timeout = 10);

		/*
		 * Receive message from Homer
		 */
	    static char get_message(DevType_t dev, message_struct* ms, uint32_t timeout = 10);

	    /*
	     * Buffer overflow callback
	     */
	    static void attach_msg_thrown(void (*function)(uint32_t));
	    template<typename T>

	    static void attach_msg_thrown(T *object, void (T::*member)(uint32_t)) {
	  	  _msg_thrown_callback.attach(object, member);
	    }

	    /*
	     * New message callback (YODA)
	     */
	    static void attach_msg_rcvd(void (*function)(void));
	    template<typename T>

	    static void attach_msg_rcvd(T *object, void (T::*member)(void)) {
	  	  _msg_rcvd_callback.attach(object, member);
	    }

	    /*
	     * Connection change callback
	     */
	    static void attach_connection_change(void (*function)(bool));
	    template<typename T>

	    static void attach_connection_change(T *object, void (T::*member)(bool)) {
	  	  _connection_change_callback.attach(object, member);
	    }

	    /*
	     * Stack size getters
	     */
	    static uint32_t get_stack_size(void);
	    static uint32_t get_free_stack(void);
	    static uint32_t get_used_stack(void);
	    static uint32_t get_max_stack(void);
	    static Thread::State get_state(void);
	    static osPriority get_priority(void);

	protected:

	    /*
	     * pointer na fyzickou vrstvu ETH nebo WIFI
	     */
	    static EthernetInterface	*_eth;

	    #if defined(TARGET_BYZANCE_YODAG2)
	    static ESP8266				*_wifi;
		#endif

		static Netsource_t			 _netsource;
		static Connection_t 		 _client_connection;
		static uint32_t				 _connection_attempts;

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
	    static struct_mqtt _connection;

		static ExtMem *_extmem;
		static bool _client_connected;
		static bool _client_subscribed;
		static char *_client_id;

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

		static int send(MqttBuffer *buffer, uint32_t retry, uint32_t timeout);

		static void destroy_client();
		static void destroy_socket();

		/*
		 * PAHO callbacks registered in subscribe
		 */
	    static void mqtt_packet_device(MQTT::MessageData& md);
	    static void mqtt_packet_yoda(MQTT::MessageData& md);

	    static void save_incomming_msg(DevType_t dev, message_struct* ms);

	    static Callback<void(uint32_t)>	_msg_thrown_callback;
	    static Callback<void(void)>		_msg_rcvd_callback;

	    static Callback<void(bool)> _connection_change_callback;

	private:

		ByzanceClient() {};
		~ByzanceClient() {};
};

#endif /* TARGET_BYZANCE_YODAG2 */

#endif /* BYZANCE_CLIENT_H_ */
