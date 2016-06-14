/*******************************************************************************
 * Copyright (c) 2014, 2015 IBM Corp.
 *
 * All rights reserved. This program and the accompanying materials
 * are made available under the terms of the Eclipse Public License v1.0
 * and Eclipse Distribution License v1.0 which accompany this distribution.
 *
 * The Eclipse Public License is available at
 *    http://www.eclipse.org/legal/epl-v10.html
 * and the Eclipse Distribution License is available at
 *   http://www.eclipse.org/org/documents/edl-v10.php.
 *
 * Contributors:
 *    Ian Craggs - initial API and implementation and/or initial documentation
 *    Ian Craggs - make sure QoS2 processing works, and add device headers
 *******************************************************************************/
 
 /**
  This is a sample program to illustrate the use of the MQTT Client library
  on the mbed platform.  The Client class requires two classes which mediate
  access to system interfaces for networking and timing.  As long as these two
  classes provide the required public programming interfaces, it does not matter
  what facilities they use underneath. In this program, they use the mbed
  system libraries.
 
 */
 
 // change this to 0 to output messages to serial instead of LCD

#define MQTTCLIENT_QOS1 1
#define MQTTCLIENT_QOS2 1

#include "mbed.h"
#include "rtos.h"

Serial pc(PC_6, PC_7); // tx, rx

DigitalOut led1(PD_12);
DigitalOut led2(PD_13);
DigitalOut led3(PD_14);
DigitalOut led4(PD_15);

#define MQTT_DEBUG 1
#define DEBUG pc.printf
#define LOG pc.printf
#define WARN pc.printf
#define ERROR pc.printf

#include "MQTTEthernet.h"
#include "MQTTClient.h"

int arrivedcount = 0;

void messageArrived(MQTT::MessageData& md)
{
    MQTT::Message &message = md.message;
    pc.printf("Message arrived: qos %d, retained %d, dup %d, packetid %d\n", message.qos, message.retained, message.dup, message.id);
    pc.printf("Topic %.*s\n", md.topicName.lenstring.len, (char*) md.topicName.lenstring.data );
    pc.printf("Payload %.*s\n", message.payloadlen, (char*)message.payload);
    ++arrivedcount;
}

void messageArrived2(MQTT::MessageData& md)
{
    MQTT::Message &message = md.message;
    pc.printf("Message arrived 2: qos %d, retained %d, dup %d, packetid %d\n", message.qos, message.retained, message.dup, message.id);
    pc.printf("Topic %.*s\n", md.topicName.lenstring.len, (char*) md.topicName.lenstring.data );
    pc.printf("Payload %.*s\n", message.payloadlen, (char*)message.payload);
    ++arrivedcount;
}

void threadLed1(void const *args) {
    while(true) {
        led1 = !led1;
        Thread::wait(100);
    }
}

void threadLed2(void const *args) {
    while(true) {
        led2 = !led2;
        Thread::wait(200);
    }
}

void threadLed3(void const *args) {
    while(true) {
        led3 = !led3;
        Thread::wait(400);
    }
}

void threadLed4(void const *args) {
    while(true) {
        led4 = !led4;
        Thread::wait(800);
    }
}


int main(int argc, char* argv[])
{   
    pc.printf("Start\n\r");

    led1 = true;

    Thread thread1(threadLed1);
    Thread thread2(threadLed2);
    Thread thread3(threadLed3);
    Thread thread4(threadLed4);

    MQTTEthernet ipstack = MQTTEthernet();
    float version = 0.5;
    
    pc.printf("IP Address is %s\n\r", ipstack.getEth().getIPAddress());

    pc.printf("HelloMQTT: version is %f\n", version);
              
    MQTT::Client<MQTTEthernet, Countdown> client = MQTT::Client<MQTTEthernet, Countdown>(ipstack);
    
    char* hostname = "192.168.65.30";
    int port = 1883;
    pc.printf("Connecting to %s:%d\n", hostname, port);
    int rc = ipstack.connect(hostname, port);
    if (rc != 0)
        pc.printf("rc from TCP connect is %d\n", rc);
 
    MQTTPacket_connectData data = MQTTPacket_connectData_initializer;       
    data.MQTTVersion = 3;
    data.clientID.cstring = "mbed-sample";
    data.username.cstring = "";
    data.password.cstring = "";
    if ((rc = client.connect(data)) != 0)
        pc.printf("rc from MQTT connect is %d\n", rc);
    
    if ((rc = client.subscribe("yoda1/a/+", MQTT::QOS2, messageArrived)) != 0)
        pc.printf("rc from MQTT subscribe is %d\n", rc);

    if ((rc = client.subscribe("yoda1/b/+", MQTT::QOS2, messageArrived2)) != 0)
        pc.printf("rc from MQTT subscribe is %d\n", rc);

    MQTT::Message message;

    // QoS 0
   /* char buf[100];
    sprintf(buf, "Hello World!  QoS 0 message from app version %f\n", version);
    message.qos = MQTT::QOS0;
    message.retained = false;
    message.dup = false;
    message.payload = (void*)buf;
    message.payloadlen = strlen(buf)+1;
    rc = client.publish(topic, message);
    while (arrivedcount < 1)
        client.yield(100);
        
    // QoS 1
    sprintf(buf, "Hello World!  QoS 1 message from app version %f\n", version);
    message.qos = MQTT::QOS1;
    message.payloadlen = strlen(buf)+1;
    rc = client.publish(topic, message);
    while (arrivedcount < 2)
        client.yield(100);
        
    // QoS 2
    sprintf(buf, "Hello World!  QoS 2 message from app version %f\n", version);
    message.qos = MQTT::QOS2;
    message.payloadlen = strlen(buf)+1;
    rc = client.publish(topic, message);
    while (arrivedcount < 3)
        client.yield(100);
            
    /*if ((rc = client.unsubscribe(topic)) != 0)
        pc.printf("rc from unsubscribe was %d\n", rc);
    
    if ((rc = client.disconnect()) != 0)
        pc.printf("rc from disconnect was %d\n", rc);
    
    ipstack.disconnect();
    
    pc.printf("Version %.2f: finish %d msgs\n", version, arrivedcount);
    */

    while(1) {
        client.yield(5000);
        pc.printf("yield\n");
    };
    //return 0;
}
