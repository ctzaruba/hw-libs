#include "mbed.h"
#include "EthernetInterface.h"
#include "TCPSocket.h"

DigitalOut	ledGrn(LED_GREEN);
Serial pc1(SERIAL_TX, SERIAL_RX);

int main() {

	HAL_RCC_MCOConfig(RCC_MCO1, RCC_MCO1SOURCE_HSE, RCC_MCODIV_1);

	wait_ms(100);

	pc1.baud(115200);

	pc1.printf("Hello world\n");

	int rc;
	int rc2;

    EthernetInterface eth;

    wait_ms(100);


    do{
    	rc = eth.connect();
    	pc1.printf("connect = %d\n", rc);

    	if(rc){
    		rc2 = eth.disconnect();
    		pc1.printf("probehl disconnect (%d)\n", rc2);
    	}

    } while(rc);

    pc1.printf(">>> jsme pripojeni\n");

    char buffer[512] = {0};

    const char *HTTP_SERVER_NAME = "developer.mbed.org";
    const char *HTTP_SERVER_FILE_PATH = "/media/uploads/mbed_official/hello.txt";
    const int HTTP_SERVER_PORT = 80;

    pc1.printf("IP: %s\n",eth.get_ip_address());

    TCPSocket sock(&eth);
        if (sock.connect(HTTP_SERVER_NAME, HTTP_SERVER_PORT) == 0) {
        	pc1.printf("HTTP: Connected to %s:%d\r\n", HTTP_SERVER_NAME, HTTP_SERVER_PORT);

            // We are constructing GET command like this:
            // GET http://developer.mbed.org/media/uploads/mbed_official/hello.txt HTTP/1.0\n\n
            strcpy(buffer, "GET ");
            strcat(buffer, HTTP_SERVER_FILE_PATH);
            strcat(buffer, " HTTP/1.0\n\n");
            // Send GET command
            sock.send(buffer, strlen(buffer));

            // Server will respond with HTTP GET's success code
            const int ret = sock.recv(buffer, sizeof(buffer) - 1);
            buffer[ret] = '\0';

            pc1.printf("HTTP: Received %d chars from server\r\n", ret);

            pc1.printf("HTTP: Received massage:\r\n\r\n");
            pc1.printf("%s", buffer);

            wait_ms(100);
        }

        /*
			pc1.printf(">>> odpojujeme se\n");
			sock.close();
			eth.disconnect();
        */


    while(1){
    	pc1.printf("IP: %s\n",eth.get_ip_address());
    	pc1.printf("MAC: %s\n",eth.get_mac_address());
    	wait_ms(500);
    	ledGrn = !ledGrn;
    }


}
