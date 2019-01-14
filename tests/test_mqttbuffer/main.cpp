#include "mbed.h"
#include "byzance.h"

#include "MqttBuffer.h"

/*
DigitalOut	ledRed(LED_RED);
DigitalOut	ledGrn(LED_GREEN);
DigitalOut	ledSys(LED_SYS);
InterruptIn button(USER_BUTTON);
*/

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

void to_computer(const char* format, ...);

MqttBuffer *incomming_mqtt_buffer;
MqttBuffer *outcomming_mqtt_buffer;

int i = 0;

void pre_init(){

	#if BYZANCE_OVER_USB
		ByzanceLogger::init(&usb);
	#else
		ByzanceLogger::init(&pc);
		pc.baud(115200);
	#endif

	ByzanceLogger::set_level(DEBUG_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

}

void init(){
	to_computer("MqttBuffer test\n");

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
    
		rc = incomming_mqtt_buffer->add_message(&msg);
		if(rc){
			to_computer("Error while adding incomming message (code=%d)\n", rc);
		} else {
			to_computer("Incomming message added succesfully\n", rc);
		}
	}

	for(i = 0; i<20; i++){
		sprintf(buffer, "toto je testovaci outcomming topic %d", i);
		msg.topic = buffer;
		sprintf(buffer, "toto je testovaci outcomming payload %d", i);
    
		msg.payload = buffer;   // Vhodne pouze kdyz mam jistotu, ze tam nebude binarni nula (msg.payload.size() vrati hodnotu po prvni terminacni nulu).                         
    //msg.payload.assign(buffer, buffer_len);   // Toto reseni je robustnejsi a string msg.payload.size() vrati i korektni hodnotu.
    
		rc = outcomming_mqtt_buffer->add_message(&msg);
		if(rc){
			to_computer("Error while adding outcomming message (code=%d)\n", rc);
		} else {
			to_computer("Outcomming message added succesfully\n", rc);
		}
	}

	incomming_mqtt_buffer->size(&size);
	to_computer("incomming_mqtt_buffer size = %d\n", size);
	outcomming_mqtt_buffer->size(&size);
	to_computer("outcomming_mqtt_buffer size = %d\n", size);

	i = 0;
	incomming_mqtt_buffer->size(&size);
	while(size){
		incomming_mqtt_buffer->pick_up_message(&msg);
		to_computer("incomming msg %d: topic=%s, payload=%s\n", i, msg.topic.c_str(), msg.payload.c_str());
		incomming_mqtt_buffer->size(&size);
		i++;
	};

	i = 0;
	outcomming_mqtt_buffer->size(&size);
	while(size){
		outcomming_mqtt_buffer->pick_up_message(&msg);
		to_computer("incomming msg %d: topic=%s, payload=%s\n", i, msg.topic.c_str(), msg.payload.c_str());
		outcomming_mqtt_buffer->size(&size);
		i++;
	}

	incomming_mqtt_buffer->size(&size);
	to_computer("incomming_mqtt_buffer size = %d\n", size);
	outcomming_mqtt_buffer->size(&size);
	to_computer("outcomming_mqtt_buffer size = %d\n", size);

	to_computer("MqttBuffer test finished\n");
}

void loop() {

	to_computer("MqttBuffer test finished\n");
	ThisThread::sleep_for(1000);
}

void to_computer(const char* format, ...){

	char buffer[256];

	va_list arg;
	va_start (arg, format);
	vsnprintf(buffer, 256, format, arg);
	va_end (arg);

	#if BYZANCE_OVER_USB
		usb.printf(buffer);
	#else
		pc.printf(buffer);
	#endif

}
