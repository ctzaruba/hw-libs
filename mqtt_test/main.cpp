#include "mbed.h"
#include "EthernetInterface.h"
#include "TCPSocket.h"

// bez nasledujiciho to nebude fungovat
#if 0
#include "byzance.h"
#endif

/*
 * MQTT CONFIG
 */
#define MQTT_MAX_MESSAGE_HANDLERS	10
#define MQTT_MAX_PACKET_SIZE		((int)2048)
#define MQTT_MAX_TOPIC_SIZE			((int)128)

/*
 * MQTT LIBRARIES
 */
#include "MQTTSocket.h"
#include "MQTTClient.h"

DigitalOut	ledGrn(LED_GREEN);
Serial pc1(SERIAL_TX, SERIAL_RX);

#define VYPIS_SRACEK 0

void message_arrived(MQTT::MessageData& md)
{
    MQTT::Message &message = md.message;
    pc1.printf("Message arrived: qos %d, retained %d, dup %d, packetid %d\n", message.qos, message.retained, message.dup, message.id);
    pc1.printf("Topic %.*s\n", md.topicName.lenstring.len, (char*) md.topicName.lenstring.data );
    pc1.printf("Payload %.*s\n", message.payloadlen, (char*)message.payload);
}

int main() {

	/*
	 * docasne kvuli tomu, ze desticka spravne neumi zapnout clock pro eth
	 * HW bug
	 */
	HAL_RCC_MCOConfig(RCC_MCO1, RCC_MCO1SOURCE_HSE, RCC_MCODIV_1);
	wait_ms(100);

	pc1.baud(115200);

	#if VYPIS_SRACEK
	pc1.printf("Hello world\n");
	#endif

	int rc;
	int rc2;

    EthernetInterface eth;

    wait_ms(100);

    do{
    	rc = eth.connect();
    	if(rc){
			#if VYPIS_SRACEK
        	pc1.printf("ethernet connect = %d\n", rc);
			#endif
    		rc2 = eth.disconnect();
			#if VYPIS_SRACEK
    		pc1.printf("probehl disconnect (%d)\n", rc2);
			#endif
    	}
    } while(rc);

	#if VYPIS_SRACEK
    pc1.printf("***********************************\n");
    pc1.printf(">>> ethernet pripojen\n");
    pc1.printf("***********************************\n");
	#endif

    MQTTSocket socket(&eth);

	char	mqtt_hostname[32] = "192.168.65.179";
	int		mqtt_port = 1881;

    do{
		#if VYPIS_SRACEK
    	pc1.printf("socket connecting to %s:%d\n", mqtt_hostname, mqtt_port);
		#endif
    	rc = socket.connect(const_cast<char*>(mqtt_hostname), 1881);
    	if(rc){
			#if VYPIS_SRACEK
    		pc1.printf(">> socket connect failed %d\n", rc);
			#endif
    		wait_ms(100);
    	}
    } while(rc);

	#if VYPIS_SRACEK
    pc1.printf("***********************************\n");
    pc1.printf(">>> socket pripojen\n");
    pc1.printf("***********************************\n");
	#endif

	char clientId[MQTT_MAX_TOPIC_SIZE];
	sprintf(clientId, "test_client");

	char mqtt_username[64];
	char mqtt_password[64];
	sprintf(mqtt_username, "user");
	sprintf(mqtt_password, "pass");

	// MQTT Connect
	MQTTPacket_connectData connect_data = MQTTPacket_connectData_initializer;
	connect_data.MQTTVersion = 3;
	connect_data.clientID.cstring = (char *)clientId;
	connect_data.username.cstring = mqtt_username;
	connect_data.password.cstring = mqtt_password;


	MQTT::Client<MQTTSocket, Countdown> client = MQTT::Client<MQTTSocket, Countdown>(socket);

    do{
		#if VYPIS_SRACEK
    	pc1.printf("Client connecting to MQTT\n");
		#endif
    	rc = client.connect(connect_data);
    	if(rc){
			#if VYPIS_SRACEK
    		pc1.printf("MQTT client connect failed %d\n", rc);
    		Thread::wait(100);
			#endif
    	}
    } while(rc);

	#if VYPIS_SRACEK
    pc1.printf("***********************************\n");
    pc1.printf(">>> client pripojen\n");
    pc1.printf("***********************************\n");
	#endif

    if ((rc = client.subscribe("#", MQTT::QOS2, message_arrived)) != 0){
		#if VYPIS_SRACEK
    	pc1.printf("rc from MQTT subscribe is %d\n", rc);
		#endif
	}

	#if VYPIS_SRACEK
    pc1.printf("***********************************\n");
    pc1.printf(">>> client subscribovan\n");
    pc1.printf("***********************************\n");
	#endif

    while(1){
		#if VYPIS_SRACEK
    	pc1.printf("yield:\n");
		#endif
        //client.yield(5000);
		#if VYPIS_SRACEK
        pc1.printf("yield probehl\n");
    	pc1.printf("IP: %s\n",eth.get_ip_address());
    	pc1.printf("MAC: %s\n",eth.get_mac_address());
		#endif
    	wait_ms(500);
    	ledGrn = !ledGrn;
    }


}
