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
#define MQTT_MAX_TOPIC_SIZE			((int)256)

/*
 * MQTT LIBRARIES
 */
#include "MQTTSocket.h"
#include "MQTTClient.h"

DigitalOut	ledGrn(LED_GREEN);
Serial pc(SERIAL_TX, SERIAL_RX);

void message_arrived(MQTT::MessageData& md)
{
    MQTT::Message &message = md.message;
    pc.printf("Message arrived: qos %d, retained %d, dup %d, packetid %d\n", message.qos, message.retained, message.dup, message.id);
    pc.printf("Topic %.*s\n", md.topicName.lenstring.len, (char*) md.topicName.lenstring.data );
    pc.printf("Payload %.*s\n", message.payloadlen, (char*)message.payload);
}

int main() {

	/*
	 * docasne kvuli tomu, ze desticka spravne neumi zapnout clock pro eth
	 * HW bug
	 */
	HAL_RCC_MCOConfig(RCC_MCO1, RCC_MCO1SOURCE_HSE, RCC_MCODIV_1);
	wait_ms(100);

	pc.baud(115200);

	pc.printf("Hello world\n");

	int rc;
	int rc2;

    EthernetInterface eth;

    wait_ms(100);

    do{
    	rc = eth.connect();
    	if(rc){
        	pc.printf("ethernet: connect = %d\n", rc);
    		do{
    			pc.printf("ethernet: trying to disconnect\n");
    			rc2 = eth.disconnect();
    			if(rc2){
    				pc.printf("ethernet: disconnect error = %d\n", rc2);
    				wait_ms(100);
    			}
    		} while(rc2);
    		wait_ms(100);
    	}
    } while(rc);

    pc.printf("ethernet: >>> connected\n");

    MQTTSocket socket(&eth);

	char	mqtt_hostname[32] = "192.168.65.179";
	int		mqtt_port = 1881;

    do{
    	pc.printf("socket: connecting to %s:%d\n", mqtt_hostname, mqtt_port);
    	rc = socket.connect(const_cast<char*>(mqtt_hostname), mqtt_port);
    	if(rc){
    		pc.printf("socket: connect failed %d\n", rc);
    		do{
    			pc.printf("socket: trying to disconnect\n");
    			rc2 = socket.disconnect();
    			if(rc2){
    				pc.printf("socket: disconnect failed %d\n", rc2);
    				wait_ms(100);
    			}
    		}while(rc2);
    		wait_ms(100);
    	}
    } while(rc);

    pc.printf("socket: >>> connected\n");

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
    	pc.printf("client: connecting to MQTT\n");
    	rc = client.connect(connect_data);
    	if(rc){
    		pc.printf("client: connect failed %d\n", rc);
    		do{
    			pc.printf("client: trying to disconnect\n");
    			rc2 = client.disconnect();
    			if(rc2){
    				pc.printf("client: disconnect error = %d\n");
    				wait_ms(100);
    			}
    		}while(rc2);
    		wait_ms(100);
    	}
    } while(rc);

    pc.printf("client: >>> connected\n");

    do{
    	rc = client.subscribe("#", MQTT::QOS2, message_arrived);
    	if(rc){
    		pc.printf("client: subscribe error = %d\n", rc);
    	}
    } while(rc);

    pc.printf("client: >>> subscribed to broker\n");

    while(1){
        client.yield(500);
    	wait_ms(500);
    	ledGrn = !ledGrn;
    }


}
