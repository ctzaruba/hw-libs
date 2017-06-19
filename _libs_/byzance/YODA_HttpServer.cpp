#if defined(TARGET_BYZANCE_YODAG2) || \
    defined(TARGET_BYZANCE_YODAG3E)

#include "YODA_HttpServer.h"

/*
 * Pointery na fyzickou vrstvu wifiny a ethernetu a prepinac, kterym reknu, co se ma pouzit
 */
EthernetInterface*		YODAHttpServer::_eth;
ESP8266*				YODAHttpServer::_wifi;
Netsource_t 			YODAHttpServer::_netsource;

TCPSocket*				YODAHttpServer::_http_socket;
TCPServer*				YODAHttpServer::_http_server;
ExtMem*					YODAHttpServer::_extmem;

char*					YODAHttpServer::_buffer;

/*
 * Threads
 */
Thread*					YODAHttpServer::_thread_http;

struct_config_yoda*		YODAHttpServer::_config;

#define THREAD_SIGNAL_SERVER_EVENT		0x01
#define THREAD_SIGNAL_SOCKET_EVENT		0x02

void YODAHttpServer::init(ExtMem* extmem) {

	YODAHttpServer::_extmem = extmem;
	// todo: udelat pres malloc a vracet navratovou hodnotu init funkci, jestli se malloc podaril
	// todo: define velikosti bufferu
	_buffer = new char[1024];

	// vlákno zatím vždy využilo max XXXX bytů
	// dostane přiděleny XX KiB
	// todo: pořešit priority vláken
	YODAHttpServer::_thread_http	= new Thread(osPriorityLow, 2048);
}

void YODAHttpServer::init_config(struct_config_yoda* config){
	YODAHttpServer::_config = config;
}

void YODAHttpServer::init_eth(EthernetInterface* eth) {
	YODAHttpServer::_eth = eth;
}

void YODAHttpServer::init_wifi(ESP8266* wifi) {
	YODAHttpServer::_wifi = wifi;
}

void YODAHttpServer::set_netsource(Netsource_t source) {
	YODAHttpServer::_netsource = source;

	switch (YODAHttpServer::_netsource) {
	case NETSOURCE_ETHERNET:
		SERVER_INFO("http: bude se pouzivat ETHERNET\n");
		break;
	case NETSOURCE_WIFI:
		SERVER_INFO("http: bude se pouzivat WIFI\n");
		break;
	default:
		SERVER_INFO("http: nezname rozhrani pro Internet\n");
	}
}

void YODAHttpServer::run() {
	YODAHttpServer::_thread_http->start(&YODAHttpServer::_thread_http_function);
}

void YODAHttpServer::stop() {
	YODAHttpServer::_thread_http->terminate();
}

void YODAHttpServer::_thread_http_function() {

	SERVER_INFO("http: pustil se HTTP thread\n");

	if (YODAHttpServer::_netsource == NETSOURCE_ETHERNET) {
		if (_http_socket == NULL) {
			_http_socket = new TCPSocket(_eth);
		}

		if (_http_server == NULL) {
			_http_server = new TCPServer(_eth);
		}

		_http_socket->set_blocking(true);
		_http_socket->set_timeout(2000);

		_http_socket->sigio(&_state_changed_sock);


		if (_http_server->bind((uint16_t) 80)) {
			SERVER_ERROR("http: bind at port 80 failed\n");
			return;
		} else {
			SERVER_DEBUG("http: bind at port 80 ok\n");
		}

		if (_http_server->listen(10) < 0) {
			SERVER_ERROR("http: tcp server listen failed.\n");
			return;
		} else {
			SERVER_INFO("http: tcp server is listening...\n");
		}

		// timeout musi byt dostatecne dlouhy, aby se request stihl vycist
		// pokud je MCU vyuzity, trva to klidne sekundu (a je to blokujici), coz zbytecne zere procesor a zdrzuje uzivatele
		// pokud timeout vyprsi, funkce accept vraci casto chybu -3001

		// todo: bylo by dobre to predelat na neblokujici a attachnout callback pri zmene stavu k http_server socketu
		// ktery by nastavil vlaknu signal a vlakno by si zpravu vycetlo
		// misto kretenskeho vycitani v cyklu furt dokola
		_http_server->set_blocking(false);
		//_http_server->set_timeout(2000);

		_http_server->sigio(&_state_changed);

	}

	SERVER_TRACE("http: server prosel skrz inicializaci\n");

	uint32_t tmp32;

	string menu;
	menu += "<h1>Menu</h1>";
	menu += "<a href=\"/\">Root</a><br />";
	menu += "<a href=\"/version\">Version</a><br />";
	menu += "<a href=\"/threads\">Threads</a><br />";
	menu += "<a href=\"/info\">Info</a><br />";
	menu += "<a href=\"/devices\">Devices</a><br />";
	menu += "<a href=\"/inputs\">Inputs</a><br />";
	menu += "<a href=\"/settings\">Settings</a><br />";

	int rc = 0;

	string request_in;
	string html_out;

	while (true) {

		if (YODAHttpServer::_netsource == NETSOURCE_ETHERNET) {
			SERVER_DEBUG("http: ceka se na prichozi pozadavek z ETHERNET\n");
		} else if (YODAHttpServer::_netsource == NETSOURCE_WIFI) {
			SERVER_DEBUG("http: ceka se na prichozi pozadavek z WIFI\n");
		}

		connection_wait:

		/*
		 * Cekani na nejaky pozadavek
		 */
		while (1) {

			/*
			 * Pokusi se zjistit, jestli je na ETH nejaky pozadavek a pripadne ho vyzvedne
			 */
			Timer tim;
			tim.start();

			osEvent evt = Thread::signal_wait(0, osWaitForever);
			if (evt.value.signals & THREAD_SIGNAL_SERVER_EVENT){

				SERVER_ERROR("http: server signal processing\n", rc);

				rc = _http_server->accept(_http_socket);
				if (!rc) {

					SERVER_ERROR("http: server accept ok\n", rc);
					//SERVER_ERROR("http: ETH ma neco noveho\n");
					//zdroj_pozadavku = 1;

					//Thread::wait(1);

					rc = _http_socket->recv(_buffer, 1023);

					//SERVER_ERROR("http: request rcvd in %d ms\n", tim.read_ms());

					if (rc > 0) {
						request_in.assign(_buffer, rc);
						SERVER_ERROR("http: socket accept ok\n", rc);
						//goto html_parse;
					} else if (rc == 0) {
						SERVER_ERROR("http: ETH recieved buffer is empty.\n");
						goto connection_wait;
					} else if (rc < 0) {
						SERVER_ERROR("http: ETH client read failed (error=%d).\n", rc);
						goto connection_wait;
					}

				} else {
					SERVER_ERROR("http: accept error = %d\n", rc);
				}
			} else {
				SERVER_ERROR("http: some weird signal = %d\n", rc);
			}
		}

		//SERVER_DEBUG("http: close connection\n");
		if (YODAHttpServer::_netsource == NETSOURCE_ETHERNET) {
			_http_socket->close();
		}

		html_out.clear();

		//Thread::wait(10);
	}
}

void YODAHttpServer::_send_response(HttpError_t code, string& data) {

	if (code == HTTP_200_OK) {
		sprintf(_buffer, "HTTP/1.1 200 OK\r\nContent-Length: %d\r\nContent-Type: text/html\r\nConnection: Close\r\n\r\n", data.length());
	} else if (code == HTTP_404_NOT_FOUND) {
		// vyrobim hlavicku
		sprintf(_buffer, "HTTP/1.1 404 Not Found\r\nContent-Length: %d\r\nContent-Type: text/html\r\nConnection: Close\r\n\r\n", data.length());
	} else {
		return;
	}

	SERVER_DEBUG("http: responding HEADER=%d bytes, DATA=%d bytes\n", strlen(_buffer), data.size());

	// hlavicka se prilepi pred data
	data = _buffer + data;

	// posle se odpoved
	if (YODAHttpServer::_netsource == NETSOURCE_ETHERNET) {
		int rc = 0;
		unsigned int remaining;
		unsigned int sent = 0;

		remaining = data.size();

		Timer t;
		t.start();

		// for some reason library sent only 1072 bytes if buffer was bigger
		while(remaining>0){

			rc = _http_socket->send((const char*) data.substr(sent).data(), remaining);
			// sent successfully
			if(rc>0){
				sent += rc;
				remaining -= rc;
				SERVER_DEBUG("server: rc=%d, total sent %d bytes, remaining %d bytes\n", rc, sent, remaining);
			} else {
				SERVER_ERROR("server: response send failed, err=%d\n", rc);
			}

			if(t.read_ms()>1000){
				SERVER_ERROR("server: response send timeout\n");
				break;
			}
		}

		SERVER_DEBUG("server: response send in %d ms\n", t.read_ms());

	}

#if defined(TARGET_BYZANCE_YODAG2)
	else if (YODAHttpServer::_netsource == NETSOURCE_WIFI) {
		_wifi->write(SOCKET_HTTP, data.data(), data.size());
	}
#endif
}

uint32_t YODAHttpServer::get_stack_size(void) {
	return _thread_http->stack_size();
}

uint32_t YODAHttpServer::get_free_stack(void) {
	return _thread_http->free_stack();
}

uint32_t YODAHttpServer::get_used_stack(void) {
	return _thread_http->used_stack();
}

uint32_t YODAHttpServer::get_max_stack(void) {
	return _thread_http->max_stack();
}

Thread::State YODAHttpServer::get_state(void){
	return _thread_http->get_state();
}

osPriority YODAHttpServer::get_priority(void){
	return _thread_http->get_priority();
}

void YODAHttpServer::_state_changed(void){
	//SERVER_INFO("server: new server event\n");
	_thread_http->signal_set(THREAD_SIGNAL_SERVER_EVENT);

}

void YODAHttpServer::_state_changed_sock(void){
	SERVER_INFO("server: new socket event\n");
}

#endif /* TARGETS DEFINED */
