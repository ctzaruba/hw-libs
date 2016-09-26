#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2HttpServer.h"

EthernetInterface *YodaG2HttpServer::_eth;

/*
 * Threads
 */
Thread *YodaG2HttpServer::_thread_http;

void YodaG2HttpServer::init(EthernetInterface* eth){

	YodaG2HttpServer::_eth = eth;

	// vlákno zatím vždy využilo max XXXX bytů
	// dostane přiděleny XX KiB
	// todo: pořešit priority vláken
	YodaG2HttpServer::_thread_http	= new Thread(osPriorityLow, 2048);
}

void YodaG2HttpServer::run(){
	YodaG2HttpServer::_thread_http->start(&YodaG2HttpServer::thread_http);
}

void YodaG2HttpServer::stop() {
	YodaG2HttpServer::_thread_http->terminate();
}

void YodaG2HttpServer::thread_http() {

    TCPServer server(_eth);
    TCPSocket client(_eth);

    client.set_blocking(false);
    client.set_timeout(1000);

    if(server.bind((uint16_t)80)){
        ByzanceLogger::error("http: bind at port 80 failed\n");
        return;
    } else {
    	ByzanceLogger::debug("http: bind at port 80 ok\n");
    }

    if(server.listen(10) < 0) {
    	ByzanceLogger::error("http: tcp server listen failed.\n");
    	return;
    } else {
    	ByzanceLogger::info("http: tcp server is listening...\n");
    }

    // TODO: něco s tím udělat a dodělat #define na velikost
    char html_in[512];

    char html_out[512];

    char header[256];

    int rc = 0;

	while(true) {

		if(server.accept(&client)){
			ByzanceLogger::error("http: failed to accept connection.\n");
		} else {
			ByzanceLogger::info("http: new connection accepted\n");

			rc = client.recv(html_in, 1023);
			html_in[rc] = 0x00; // terminacni nula na konec


			if(rc==0){
				ByzanceLogger::error("http: recieved buffer is empty.\n");
			} else if (rc<0){
				ByzanceLogger::error("http: client read failed.\n");
			} else {

				/*
				 * Zobrazím request
				 */
				ByzanceLogger::debug("-------------------------------------------\n");
				ByzanceLogger::debug("http: received REQUEST = %d bytes\n", rc);
				ByzanceLogger::debug("http: received data = %s", html_in);
				ByzanceLogger::debug("-------------------------------------------\n");

				/*
				 * Rozparsuju request
				 */
				if(strncmp(html_in, "GET / HTTP/", 11) == 0){

					ByzanceLogger::debug("\n*******************************************\n");

					ByzanceLogger::debug(">>>>>>>>>>>>> Je to GET na ROOT\n");

					// vyrobim odpoved
					sprintf(html_out, "<html>"
					"<head><title>Byzance Yoda G2 ethernet test</title></head>"
					"<body><h2>Byzance Yoda G2 ethernet test</h2>"
					"</body></html>");

					// vyrobim hlavicku
					sprintf(header, "HTTP/1.1 200 OK\r\nContent-Length: %d\r\nContent-Type: text/html\r\nConnection: Close\r\n\r\n", strlen(html_out));

					// vypisu si velikost hlavicky
					ByzanceLogger::debug("http: response HEADER = %d bytes\n", strlen(header));
					ByzanceLogger::debug("http: header data = %s", header);

					// poslu hlavicku
					client.send(header,strlen(header));

					// vypisu si velikost odpovedi
					ByzanceLogger::debug("http: response HTML = %d bytes\n", strlen(html_out));
					ByzanceLogger::debug("http: response data = %s", html_out);

					// poslu odpoved
	                client.send(html_out,strlen(html_out));

					ByzanceLogger::debug("\n*******************************************\n");

				} else if(strncmp(html_in, "GET /favicon.ico HTTP/", 22) == 0){

					ByzanceLogger::debug("\n*******************************************\n");
					ByzanceLogger::debug(">>>>>>>>>>>> Je to GET na FAVICON\n");

					// vyrobim hlavicku
					sprintf(header, "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nContent-Type: text/html\r\nConnection: Close\r\n\r\n");

					// vypisu si velikost hlavicky
					ByzanceLogger::debug("http: response HEADER = %d bytes\n", strlen(header));
					ByzanceLogger::debug("http: header data = %s", header);

					// poslu hlavicku
					client.send(header,strlen(header));

					ByzanceLogger::debug("\n*******************************************\n");

				} else {

					ByzanceLogger::debug(">>>>>>>>>>>> NEPODPORUJEME\n");

					// vyrobim odpoved
					sprintf(html_out, "<html><body>Neco je spatne, bez zpet</body></html>");

					// vyrobim hlavicku
					sprintf(header, "HTTP/1.1 404 Not Found\r\nContent-Length: %d\r\nContent-Type: text/html\r\nConnection: Close\r\n\r\n", strlen(html_out));

					// poslu hlavicku
					client.send(header,strlen(header));

					 client.send(html_out,strlen(html_out));

				}



			}

            ByzanceLogger::debug("http: close connection\n");
            client.close();
		}

		Thread::wait(10);
	}
}


#endif /* TARGET_BYZANCE_YODAG2 */
