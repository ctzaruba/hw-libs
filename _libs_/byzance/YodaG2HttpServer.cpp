#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2HttpServer.h"

/*
 * Pointers
 */
EthernetInterface	*YodaG2HttpServer::_eth;
TCPSocket			*YodaG2HttpServer::_http_socket;
TCPServer			*YodaG2HttpServer::_http_server;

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

	if(_http_socket==NULL){
		_http_socket = new TCPSocket(_eth);
	}

	if(_http_server==NULL){
		_http_server = new TCPServer(_eth);
	}

	_http_socket->set_blocking(false);
	_http_socket->set_timeout(1000);

    if(_http_server->bind((uint16_t)80)){
        ByzanceLogger::error("http: bind at port 80 failed\n");
        return;
    } else {
    	ByzanceLogger::debug("http: bind at port 80 ok\n");
    }

    if(_http_server->listen(10) < 0) {
    	ByzanceLogger::error("http: tcp server listen failed.\n");
    	return;
    } else {
    	ByzanceLogger::info("http: tcp server is listening...\n");
    }

    // TODO: něco s tím udělat a dodělat #define na velikost
    char html_in[512];

    string menu;
    menu+="<h1>Menu:</h1>";
    menu+="<a href=\"/\">Root</a><br />";
    menu+="<a href=\"/config\">Config</a><br />";
    menu+="<a href=\"/devices\">Devices</a><br />";

    string html_out;

    int rc = 0;

	while(true) {

		if(_http_server->accept(_http_socket)){
			ByzanceLogger::error("http: failed to accept connection.\n");
		} else {
			ByzanceLogger::info("http: new connection accepted\n");

			rc = _http_socket->recv(html_in, 1023);
			html_in[rc] = 0x00; // terminacni nula na konec


			if(rc==0){
				ByzanceLogger::error("http: recieved buffer is empty.\n");
			} else if (rc<0){
				ByzanceLogger::error("http: client read failed.\n");
			} else {

				/*
				 * Zobrazím request
				 */
				ByzanceLogger::debug("###########################################\n");
				ByzanceLogger::debug("http: received REQUEST = %d bytes\n", rc);
				ByzanceLogger::debug("http: received data = %s", html_in);
				ByzanceLogger::debug("###########################################\n");

				/************************************************
				 * ROOT
				 ************************************************/
				if(strncmp(html_in, "GET / HTTP/", 11) == 0){

					ByzanceLogger::info("http: requesting root\n");

					// vyrobim odpoved
					html_out+="<html><head><title>Byzance Yoda G2</title></head><body>";
					html_out+=menu;
					html_out+="<h1>Root</h1>";
					html_out+="Nejaka stranka";
					html_out+="</body></html>";

					send_response(HTTP_200_OK, html_out);

				/************************************************
				 * FAVICON
				 ************************************************/
				} else if(strncmp(html_in, "GET /favicon.ico HTTP/", 22) == 0){

					ByzanceLogger::info("http: requesting favicon\n");

					send_response(HTTP_404_NOT_FOUND, html_out);

				/************************************************
				 * CONFIG
				 ************************************************/
				} else if(strncmp(html_in, "GET /config HTTP/", 17) == 0){

					ByzanceLogger::info("http: requesting config\n");

					// vyrobim odpoved
					html_out+="<html><head><title>Byzance Yoda G2</title></head><body>";
					html_out+=menu;
					html_out+="<h1>Config</h1>";
					html_out+="Nejaka stranka s configem";
					html_out+="</body></html>";

					send_response(HTTP_404_NOT_FOUND, html_out);

				/************************************************
				 * DEVICES
				 ************************************************/
				} else if(strncmp(html_in, "GET /devices HTTP/", 18) == 0){

					ByzanceLogger::info("http: requesting devices\n");

					// vyrobim odpoved
					html_out+="<html><head><title>Byzance Yoda G2</title></head><body>";
					html_out+=menu;
					html_out+="<h1>Devices</h1>";
					html_out+="Nejaka stranka s devices";

					html_out+="</body></html>";

					send_response(HTTP_404_NOT_FOUND, html_out);

				} else {

					ByzanceLogger::error("http: E404\n");

					// vyrobim odpoved
					// vyrobim odpoved
					html_out+="<html><head><title>Byzance Yoda G2</title></head><body>";
					html_out+=menu;
					html_out+="<h1>ERROR 404 - Not Found</h1>";
					html_out+="Neco je spatne";
					html_out+="</body></html>";

					send_response(HTTP_404_NOT_FOUND, html_out);

				}

			}

            ByzanceLogger::debug("http: close connection\n");
            _http_socket->close();

            html_out.clear();
		}

		Thread::wait(10);
	}
}

void YodaG2HttpServer::send_response(HttpErrorCodes_TypeDef code, string& data){

	// todo: taky by to mohl byt string
    char header[256];

    if(code==HTTP_200_OK){
    	sprintf(header, "HTTP/1.1 200 OK\r\nContent-Length: %d\r\nContent-Type: text/html\r\nConnection: Close\r\n\r\n", data.length());
    } else if (code==HTTP_404_NOT_FOUND){
    	// vyrobim hlavicku
    	sprintf(header, "HTTP/1.1 404 Not Found\r\nContent-Length: %d\r\nContent-Type: text/html\r\nConnection: Close\r\n\r\n", data.length());
    } else {
    	return;
    }

    ByzanceLogger::debug("***********************************************************\n");

    // vypisu si velikost hlavicky
    ByzanceLogger::debug("http: response HEADER = %d bytes\n", strlen(header));
    ByzanceLogger::debug("http: header data = %s", header);

	// poslu hlavicku
    _http_socket->send(header, strlen(header));

	// vypisu si velikost odpovedi, pokud nejaka je
    if(data.length()){

		ByzanceLogger::debug("http: response HTML = %d bytes\n", data.length());
		ByzanceLogger::debug("http: response data = %s", data.c_str());

		// poslu data
		_http_socket->send(data.c_str(), data.length());

    } else {
    	ByzanceLogger::debug("http: response HTML is EMPTY\n");
    }

    ByzanceLogger::debug("***********************************************************\n");

}


#endif /* TARGET_BYZANCE_YODAG2 */
