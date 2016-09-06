#include "mbed.h"
#include "byzance.h"

#include "MqttBuffer.h"

DigitalOut	ledRed(LED_RED);
DigitalOut	ledGrn(LED_GREEN);
DigitalOut	ledSys(LED_SYS);
InterruptIn button(USER_BUTTON);

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

MqttBuffer *incomming_mqtt_buffer;
MqttBuffer *outcomming_mqtt_buffer;

int i = 0;

int main(int argc, char* argv[])
{

	BYZANCE_UNUSED_ARG(argc);
	BYZANCE_UNUSED_ARG(argv);

	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_DEBUG);

	pc.baud(115200);

	pc.printf("MqttBuffer test\n");

	incomming_mqtt_buffer = new MqttBuffer;
	outcomming_mqtt_buffer = new MqttBuffer;

	int rc = 0;
	uint32_t size;

	message_struct msg;
	char buffer[100];

	for(i = 0; i<10; i++){
		sprintf(buffer, "toto je testovaci incomming topic %d", i);
		msg.topic = buffer;
		sprintf(buffer, "toto je testovaci incomming payload %d", i);
    
		msg.payload = buffer;   // Vhodne pouze kdyz mam jistotu, ze tam nebude binarni nula (msg.payload.size() vrati hodnotu po prvni terminacni nulu).                         
    //msg.payload.assign(buffer, buffer_len);   // Toto reseni je robustnejsi a string msg.payload.size() vrati i korektni hodnotu.
    
		rc = incomming_mqtt_buffer->add_message(msg);
		if(rc){
			pc.printf("Error while adding incomming message (code=%d)\n", rc);
		} else {
			pc.printf("Incomming message added succesfully\n", rc);
		}
	}

	for(i = 0; i<20; i++){
		sprintf(buffer, "toto je testovaci outcomming topic %d", i);
		msg.topic = buffer;
		sprintf(buffer, "toto je testovaci outcomming payload %d", i);
    
		msg.payload = buffer;   // Vhodne pouze kdyz mam jistotu, ze tam nebude binarni nula (msg.payload.size() vrati hodnotu po prvni terminacni nulu).                         
    //msg.payload.assign(buffer, buffer_len);   // Toto reseni je robustnejsi a string msg.payload.size() vrati i korektni hodnotu.
    
		rc = outcomming_mqtt_buffer->add_message(msg);
		if(rc){
			pc.printf("Error while adding outcomming message (code=%d)\n", rc);
		} else {
			pc.printf("Outcomming message added succesfully\n", rc);
		}
	}

	incomming_mqtt_buffer->size(&size);
	pc.printf("incomming_mqtt_buffer size = %d\n", size);
	outcomming_mqtt_buffer->size(&size);
	pc.printf("outcomming_mqtt_buffer size = %d\n", size);

	i = 0;
	incomming_mqtt_buffer->size(&size);
	while(size){
		incomming_mqtt_buffer->get_message(&msg);
		pc.printf("incomming msg %d: topic=%s, payload=%s\n", i, msg.topic.c_str(), msg.payload.c_str());
		incomming_mqtt_buffer->size(&size);
		i++;
	};

	i = 0;
	outcomming_mqtt_buffer->size(&size);
	while(size){
		outcomming_mqtt_buffer->get_message(&msg);
		pc.printf("incomming msg %d: topic=%s, payload=%s\n", i, msg.topic.c_str(), msg.payload.c_str());
		outcomming_mqtt_buffer->size(&size);
		i++;
	}

	incomming_mqtt_buffer->size(&size);
	pc.printf("incomming_mqtt_buffer size = %d\n", size);
	outcomming_mqtt_buffer->size(&size);
	pc.printf("outcomming_mqtt_buffer size = %d\n", size);

	pc.printf("MqttBuffer test finished\n");

	while(true) {


		ledSys = !ledSys;
		wait_ms(200);
	}
}
