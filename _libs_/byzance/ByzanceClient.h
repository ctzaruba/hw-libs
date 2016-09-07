#if defined(TARGET_BYZANCE_YODAG2)

#include "mbed.h"
#include "ExtMem.h"

#include "MQTTSocket.h"
#include "MQTTClient.h"

#include "ByzanceConfig.h"
#include "MqttBuffer.h"

class ByzanceClient {

	public:

		static void init(ExtMem* extmem, char* client_id);
		static void run();
		static void stop();
		static bool is_connected();
		static char send(message_struct ms);

	protected:

	    static EthernetInterface                                                                        *_eth;
	    static MQTTSocket                                                                               *_socket;
	    static MQTT::Client<MQTTSocket, Countdown, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>     *_client;

	    /*
	     * Thread pointers
	     */
	    static Thread *_thread_connection;
	    static Thread *_thread_sending;

		static char *_normal_broker_hostname;
		static int	_normal_broker_port;
		static char *_normal_broker_username;
		static char *_normal_broker_password;

	    static char *_macAddress;
		static ExtMem *_extmem;
		static bool _connected;
		static char *_client_id;

	    static MqttBuffer *_buffer_yoda_incomming;
	    static MqttBuffer *_buffer_yoda_outcomming;
	    static MqttBuffer *_buffer_device_incomming;
	    static MqttBuffer *_buffer_device_outcomming;

		static void subscribe();

		/*
		 * Thread functions
		 */
		static void thread_connection();
		static void thread_sending();

	    static void mqtt_packet_device(MQTT::MessageData& md);
	    static void mqtt_packet_yoda(MQTT::MessageData& md);

	private:
		ByzanceClient() {};
		~ByzanceClient() {};
};

#endif
