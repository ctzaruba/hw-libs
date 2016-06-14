#include "mbed.h"
#include "EthernetInterface.h"
#include <string.h>

#define PORT   80

EthernetInterface eth;

TCPSocketServer svr;
bool serverIsListened = false;

TCPSocketConnection client;
bool clientIsConnected = false;

DigitalOut led1(PD_12); //server listning status
DigitalOut led2(PD_13); //socket connecting status
DigitalOut led3(PD_14);

Ticker ledTick;

Serial pc(PC_6, PC_7); // tx, rx

void ledTickfunc()
{
    led3 = !led3;
    if(serverIsListened)  {
        led1 = !led1;
    } else {
        led1 = false;
    }
}

int main (void)
{
    pc.printf("START.\n\r");

    ledTick.attach(&ledTickfunc, 0.5);
    //setup ethernet interface
    int rInit = eth.init(); //Use DHCP
    pc.printf("init returns %i\n\r", rInit);
    int rConnect = eth.connect();
    pc.printf("connect returns %i\n\r", rConnect);
    pc.printf("IP Address is %s\n\r", eth.getIPAddress());

    //setup tcp socket
    if(svr.bind(PORT)< 0) {
        pc.printf("tcp server bind failed.\n\r");
        return -1;
    } else {
        pc.printf("tcp server bind successed.\n\r");
        serverIsListened = true;
    }

    if(svr.listen(1) < 0) {
        pc.printf("tcp server listen failed.\n\r");
        return -1;
    } else {
        pc.printf("tcp server is listening...\n\r");
    }

    //listening for http GET request
    while (serverIsListened) {
        //blocking mode(never timeout)
        if(svr.accept(client)<0) {
            pc.printf("failed to accept connection.\n\r");
        } else {
            pc.printf("connection success!\n\rIP: %s\n\r",client.get_address());
            clientIsConnected = true;
            led2 = true;
            
            while(clientIsConnected) {
                char buffer[1024] = {};
                switch(client.receive(buffer, 1023)) {
                    case 0:
                        pc.printf("recieved buffer is empty.\n\r");
                        clientIsConnected = false;
                        break;
                    case -1:
                        pc.printf("failed to read data from client.\n\r");
                        clientIsConnected = false;
                        break;
                    default:
                        pc.printf("Recieved Data: %d\n\r\n\r%.*s\n\r",strlen(buffer),strlen(buffer),buffer);
                        if(buffer[0] == 'G' && buffer[1] == 'E' && buffer[2] == 'T' ) {
                            pc.printf("GET request incomming.\n\r");
                            //setup http response header & data
                            char echoHeader[256] = {};
                            sprintf(echoHeader,"HTTP/1.1 200 OK\n\rContent-Length: %d\n\rContent-Type: text\n\rConnection: Close\n\r\n\r",strlen(buffer));
                            client.send(echoHeader,strlen(echoHeader));
                            client.send(buffer,strlen(buffer));
                            clientIsConnected = false;
                            pc.printf("echo back done.\n\r");
                        }
                        break;
                }
            }
            pc.printf("close connection.\n\rtcp server is listening...\n\r");
            client.close();
            led2 = false;
        }
    }
}
