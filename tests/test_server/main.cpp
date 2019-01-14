#include "mbed.h"
#include "EthernetInterface.h"
#include "TCPSocket.h"

#include <algorithm>

DigitalOut	ledGrn(LED_GREEN);
Serial pc1(SERIAL_TX, SERIAL_RX);

bool find_substring(const char *first, const char *last, const char *s_first, const char *s_last) {
    const char *f = std::search(first, last, s_first, s_last);
    return (f != last);
}

int main() {

  // clock pro ethernetovy radic
  // zatim docasne
	HAL_RCC_MCOConfig(RCC_MCO1, RCC_MCO1SOURCE_HSE, RCC_MCODIV_1);

	wait_ms(100);

	pc1.baud(115200);

	pc1.printf("Hello world\n");

	int rc;
	int rc2;

    EthernetInterface eth;

    //ThisThread::sleep_for(1000);

    do{
    	rc = eth.connect();
    	pc1.printf("connect = %d\n", rc);

    	if(rc){
    		rc2 = eth.disconnect();
    		pc1.printf("probehl disconnect (%d)\n", rc2);
    	}

    } while(rc);

    //ThisThread::sleep_for(1000);

    pc1.printf(">>> jsme pripojeni\n");


    pc1.printf("IP: %s\n",eth.get_ip_address());

    TCPServer server(&eth);
    TCPSocket client(&eth);

    bool serverIsListened = false;
    bool clientIsConnected = false;

    pc1.printf("server created\n");

    if(server.bind((uint16_t)80)){
        pc1.printf("bind failed\n");
    } else {
        pc1.printf("bind ok\n");
        serverIsListened = true;
    }

    if(server.listen(10) < 0) {
        pc1.printf("tcp server listen failed.\n");
    } else {
        pc1.printf("tcp server is listening...\n");
    }

    while(1){
    	if(server.accept(&client)){
    		pc1.printf("failed to accept connection.\n");
    	} else {
            pc1.printf("connection success!\n");
            clientIsConnected = true;

            while(clientIsConnected) {
                char buffer[1024] = {};

                switch(client.recv(buffer, 1023)) {
                    case 0:
                        pc1.printf("recieved buffer is empty.\n");
                        clientIsConnected = false;
                        break;
                    case -1:
                    	pc1.printf("failed to read data from client.\n");
                        clientIsConnected = false;
                        break;
                    default:
                    	pc1.printf("Recieved Data: %d\n\n%.*s\n",strlen(buffer),strlen(buffer),buffer);
                        if(buffer[0] == 'G' && buffer[1] == 'E' && buffer[2] == 'T' ) {
                            pc1.printf("GET request incomming.\n");

                                //setup http response header & data
                                char responseHtml[2048] = {};
                                sprintf(responseHtml,
                                    "<html>"
                                	"<head><title>Byzance Ioda G2 ethernet test</title></head>"
                                    "<h2>Byzance Ioda G2 ethernet test</h2>"
                                    "</body></html>");
                                //char echoHeader[256] = {};
                                //sprintf(echoHeader,"HTTP/1.1 200 OK\n\rContent-Length: %d\n\rContent-Type: text\n\rConnection: Close\n\r\n\r",strlen(echoHeader));
                                //client.send(echoHeader,strlen(echoHeader));
                                client.send(responseHtml,strlen(responseHtml));
                                clientIsConnected = false;
                                pc1.printf("echo back done.\n");

                        }
                        break;
                }
            }
            pc1.printf("close connection.\ntcp server is listening...\n");
            client.close();
        }
    }

    while(1){
    	pc1.printf("IP: %s\n",eth.get_ip_address());
    	pc1.printf("MAC: %s\n",eth.get_mac_address());
    	wait_ms(500);
    	ledGrn = !ledGrn;
    }

}
