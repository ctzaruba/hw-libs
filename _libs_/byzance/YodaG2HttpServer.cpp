#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2HttpServer.h"

EthernetInterface *YodaG2HttpServer::_eth;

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

	while(true) {
		Thread::wait(100);
	}
}


#endif /* TARGET_BYZANCE_YODAG2 */
