#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2HttpServer.h"

/*
 * Pointery na fyzickou vrstvu wifiny a ethernetu a prepinac, kterym reknu, co se ma pouzit
 */
EthernetInterface	*YodaG2HttpServer::_eth;
ESP8266				*YodaG2HttpServer::_wifi;
Netsource_t			 YodaG2HttpServer::_netsource;

TCPSocket			*YodaG2HttpServer::_http_socket;
TCPServer			*YodaG2HttpServer::_http_server;
ExtMem				*YodaG2HttpServer::_extmem;

//char				*YodaG2HttpServer::_html_in;
char				*YodaG2HttpServer::_buffer;
//char				*YodaG2HttpServer::_header;

//char zdroj_pozadavku = 0;

/*
 * Threads
 */
Thread *YodaG2HttpServer::_thread_http;

void YodaG2HttpServer::init(ExtMem* extmem){

	YodaG2HttpServer::_extmem	= extmem;

    // TODO: něco s tím udělat a dodělat #define na velikost
    //_html_in = new char[1024];

    // todo: define
    _buffer = new char[1024];

	// todo: taky by to mohl byt string
    //_header = new char[256];

	// vlákno zatím vždy využilo max XXXX bytů
	// dostane přiděleny XX KiB
	// todo: pořešit priority vláken
	YodaG2HttpServer::_thread_http	= new Thread(osPriorityLow, 1024);
}

void YodaG2HttpServer::init_eth(EthernetInterface* eth){
	YodaG2HttpServer::_eth = eth;
}

void YodaG2HttpServer::init_wifi(ESP8266* wifi){
	YodaG2HttpServer::_wifi = wifi;
}

void YodaG2HttpServer::set_netsource(Netsource_t source){
	YodaG2HttpServer::_netsource = source;

	switch(YodaG2HttpServer::_netsource){
		case NETSOURCE_ETHERNET:
			ByzanceLogger::info("http: bude se pouzivat ETHERNET\n");
			break;
		case NETSOURCE_WIFI:
			ByzanceLogger::info("http: bude se pouzivat WIFI\n");
			break;
		default:
			ByzanceLogger::info("http: nezname rozhrani pro Internet\n");
	}
}

void YodaG2HttpServer::run(){
	YodaG2HttpServer::_thread_http->start(&YodaG2HttpServer::thread_http);
}

void YodaG2HttpServer::stop() {
	YodaG2HttpServer::_thread_http->terminate();
}

void YodaG2HttpServer::thread_http() {

	ByzanceLogger::info("http: pustil se HTTP thread\n");

	if(YodaG2HttpServer::_netsource == NETSOURCE_ETHERNET){
		if(_http_socket==NULL){
			_http_socket = new TCPSocket(_eth);
		}

		if(_http_server==NULL){
			_http_server = new TCPServer(_eth);
		}

		_http_socket->set_blocking(true);
		_http_socket->set_timeout(10);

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

		_http_server->set_blocking(false);

		// volitelne k set_blocking, default 0
		//_http_server->set_timeout(1000);
	}

	ByzanceLogger::debug("HTTP server prosel skrz inicializaci\n");

    uint32_t tmp32;

    string menu;
    menu+="<h1>Menu</h1>";
    menu+="<a href=\"/\">Root</a><br />";
    menu+="<a href=\"/version\">Version</a><br />";
    menu+="<a href=\"/threads\">Threads</a><br />";
    menu+="<a href=\"/info\">Info</a><br />";
    menu+="<a href=\"/devices\">Devices</a><br />";
    menu+="<a href=\"/inputs\">Inputs</a><br />";
    menu+="<a href=\"/settings\">Settings</a><br />";

    int rc = 0;

    string wifidata;
    string html_out;

	while(true) {

		if(YodaG2HttpServer::_netsource == NETSOURCE_ETHERNET){
			ByzanceLogger::debug("http: ceka se na prichozi pozadavek z ETHERNET\n");
		} else if(YodaG2HttpServer::_netsource == NETSOURCE_WIFI){
			ByzanceLogger::debug("http: ceka se na prichozi pozadavek z WIFI\n");
		}

		connection_wait:

		// TODO: vyrobit nejaky enum nebo tak neco
		//zdroj_pozadavku = 0;

		/*
		 * Cekani na nejaky pozadavek
		 */
		while(1){

			if(YodaG2HttpServer::_netsource == NETSOURCE_ETHERNET){

				/*
				 * Pokusi se zjistit, jestli je na ETH nejaky pozadavek a pripadne ho vyzvedne
				 */
				rc = _http_server->accept(_http_socket);
				if(!rc){
					//ByzanceLogger::error("http: ETH ma neco noveho\n");
					//zdroj_pozadavku = 1;

					rc = _http_socket->recv(_buffer, 1023);
					//_buffer[rc] = 0x00; // terminacni nula na konec
					wifidata.assign(_buffer);

					if(rc>0){
						goto html_parse;
					} else if(rc==0){
						ByzanceLogger::error("http: ETH recieved buffer is empty.\n");
						goto connection_wait;
					} else if (rc<0){
						ByzanceLogger::error("http: client read failed (error=%d).\n", rc);
						goto connection_wait;
					}
				}

				/*
				 * Pokusi se zjistit, jestli je na WIFI nejaky pozadavek a pripadne ho vyzvedne
				 */
			} else if (YodaG2HttpServer::_netsource == NETSOURCE_WIFI){

				if(_wifi->read(SOCKET_HTTP, wifidata)>0){
					goto html_parse;
				} else {
					goto connection_wait;
				}
			}
		}

		html_parse:

		/*
		 * Zobrazím request
		 */

		#if ENABLE_HTTP_THREAD_MESSAGES
		ByzanceLogger::debug("###########################################\n");
		#endif

		ByzanceLogger::debug("http: received REQUEST = %d bytes from ", wifidata.length());
		if(YodaG2HttpServer::_netsource == NETSOURCE_ETHERNET){
			ByzanceLogger::debug("ETH\n");
		} else if (YodaG2HttpServer::_netsource == NETSOURCE_WIFI) {
			ByzanceLogger::debug("WIFI\n");
		}

		#if ENABLE_HTTP_THREAD_MESSAGES
		ByzanceLogger::debug("http: received data = %s", _html_in);
		ByzanceLogger::debug("###########################################\n");
		#endif

		/************************************************
		 * ROOT
		 ************************************************/
		if(wifidata.compare(0, 11, "GET / HTTP/") == 0){

			ByzanceLogger::info("http: requesting root\n");

			// vyrobim odpoved
			html_out+="<html><head><title>Byzance Yoda G2</title></head><body>";
			if(YodaG2HttpServer::_netsource == NETSOURCE_ETHERNET){
				html_out+="<h2>TOTO JE YODA ETERNET</h2>";
			} else if(YodaG2HttpServer::_netsource == NETSOURCE_WIFI){
				html_out+="<h2>TOTO JE YODA WIFI</h2>";
			}
			html_out+=menu;
			html_out+="</body></html>";

			send_response(HTTP_200_OK, html_out);

		/************************************************
		 * VERSION
		 ************************************************/
		} else if(wifidata.compare(0, 18, "GET /version HTTP/") == 0){

			ByzanceLogger::info("http: requesting version\n");

			// vyrobim odpoved
			html_out+="<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out+=menu;
			html_out+="<h1>Version</h1>";
			html_out+="<h2>Firmware version</h2>\n";
			html_out+="<ul>\n";
			sprintf(_buffer, "<li>version_core: %s %u.%u.%u</li>\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_SUBMINOR);
			html_out+=_buffer;
			sprintf(_buffer,"<li>version_lib: %s %d.%d.%d</li>\n", (char*)BYZANCE_LIB_NAME, (unsigned int)BYZANCE_LIB_VERSION_MAJOR, (unsigned int)BYZANCE_LIB_VERSION_MINOR, (unsigned int)BYZANCE_LIB_VERSION_SUBMINOR);
			html_out+=_buffer;
			sprintf(_buffer,"<li>version_mbed: %s</li>\n", TOSTRING(MBED_LIBRARY_VERSION));
			html_out+=_buffer;
			sprintf(_buffer,"<li>build_id: %s</li>\n", TOSTRING(__BUILD_ID__));
			html_out+=_buffer;

			struct tm tmp_time;
			tmp_time.tm_year	= __BUILD_YEAR_LEN4__ - 1900;	// years since 1900
			tmp_time.tm_mon		= __BUILD_MONTH__ - 1; 			// months since January 0-11
			tmp_time.tm_mday	= __BUILD_DAY__;
			tmp_time.tm_hour	= __BUILD_HOUR__;
			tmp_time.tm_min		= __BUILD_MINUTE__;
			tmp_time.tm_sec		= __BUILD_SECOND__;

			time_t unix_timestamp = mktime(&tmp_time);
			sprintf(_buffer,"<li>build_datetime: %d</li>\n", (int)unix_timestamp);
			html_out+=_buffer;
			html_out+="</ul>\n";

			html_out+="<h2>Bootloader version</h2>";
			html_out+="<ul>\n";

			// determine bootloader version
			char bootloader_version[4];
			YodaG2HttpServer::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_VERSION, bootloader_version, EXTMEM_SIZEOF_BOOTLOADER_VERSION);
			sprintf(_buffer, "<li>version: %c%u.%u.%u</li>\n", (char)bootloader_version[0], (unsigned int)bootloader_version[1], (unsigned int)bootloader_version[2], (unsigned int)bootloader_version[3]);
			html_out+=_buffer;

			// determine bootloader build id
			char bootloader_build_id[EXTMEM_SIZEOF_BOOTLOADER_BUILD_ID];
			YodaG2HttpServer::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_BUILD_ID, bootloader_build_id, EXTMEM_SIZEOF_BOOTLOADER_BUILD_ID);
			sprintf(_buffer, "<li>build_id: %s</li>\n", (char*)bootloader_build_id);
			html_out+=_buffer;

			uint32_t bootloader_timestamp;
			YodaG2HttpServer::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_BUILD_TIMESTAMP, &bootloader_timestamp, EXTMEM_SIZEOF_BOOTLOADER_BUILD_TIMESTAMP);
			sprintf(_buffer, "<li>build_datetime: %d</li>\n", (char)bootloader_timestamp);
			html_out+=_buffer;

			html_out+="</ul>\n";

			html_out+="</body></html>";

			send_response(HTTP_200_OK, html_out);

		/************************************************
		 * THREADS
		 ************************************************/
		} else if(wifidata.compare(0, 18, "GET /threads HTTP/") == 0){

			ByzanceLogger::info("http: requesting threads\n");

			// vyrobim odpoved
			html_out+="<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out+="<script>setTimeout(function(){window.location.reload(1);}, 1000);</script>";
			html_out+=menu;
			html_out+="<h1>Threads</h1>";

			html_out+="<div style=\"color:#FF0000\">Note: this page is self-refreshing every second</div>";

#if HTML_SHOW_THREAD_BYZANCE
			/****************************
			 * BYZANCE THREAD
			****************************/

			html_out+="<h2>Byzance thread overview</h2>\n";
			html_out+="<ul>\n";

			/*
			 * byzance stack size
			 */
			sprintf(_buffer, "<li>stack_size = %d</li>\n", (int)Byzance::get_stack_size());
			html_out+=_buffer;

			/*
			 * byzance free stack
			 */
			// tady jsou rovnitka naopak, protoze cim vic free, tim lip
			tmp32 = (Byzance::get_free_stack() * 100)/Byzance::get_stack_size();
			if(tmp32<30){
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			} else if (tmp32<70){
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			}
			html_out+=_buffer;
			sprintf(_buffer, "free_stack = %d (%d  %%)</div></li>", (int)Byzance::get_free_stack(), (int)tmp32);
			html_out+=_buffer;

			/*
			 * byzance used stack
			 */
			tmp32 = (Byzance::get_used_stack() * 100)/Byzance::get_stack_size();
			if(tmp32<70){
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32<90){
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			html_out+=_buffer;
			sprintf(_buffer, "used_stack = %d (%d  %%)</div></li>", (int)Byzance::get_used_stack(), (int)tmp32);
			html_out+=_buffer;

			/*
			 * byzance max stack
			 */
			tmp32 = (Byzance::get_max_stack() * 100)/Byzance::get_stack_size();
			if(tmp32<70){
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32<90){
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			html_out+=_buffer;
			sprintf(_buffer, "max_stack = %d (%d  %%)</div></li>", (int)Byzance::get_max_stack(), (int)tmp32);
			html_out+=_buffer;
			html_out+="</ul>\n";
#endif

#if HTML_SHOW_THREAD_CLIENT
			/****************************
			 * CLIENT THREAD
			 ****************************/
			html_out+="<h2>MQTT Client thread overview</h2>\n";
			html_out+="<ul>\n";

			/*
			 * client stack size
			 */
			sprintf(_buffer, "<li>stack_size = %d</li>\n", (int)ByzanceClient::get_stack_size());
			html_out+=_buffer;

			/*
			 * client free stack
			 */
			// tady jsou rovnitka naopak, protoze cim vic free, tim lip
			tmp32 = (ByzanceClient::get_free_stack() * 100)/ByzanceClient::get_stack_size();
			if(tmp32<30){
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			} else if (tmp32<70){
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			}
			html_out+=_buffer;
			sprintf(_buffer, "free_stack = %d (%d  %%)</div></li>\n", (int)ByzanceClient::get_free_stack(), (int)tmp32);
			html_out+=_buffer;

			/*
			 * client used stack
			 */
			tmp32 = (ByzanceClient::get_used_stack() * 100)/ByzanceClient::get_stack_size();
			if(tmp32<70){
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32<90){
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			html_out+=_buffer;
			sprintf(_buffer, "used_stack = %d (%d  %%)</div></li>", (int)ByzanceClient::get_used_stack(), (int)tmp32);
			html_out+=_buffer;

			/*
			 * client max stack
			 */
			tmp32 = (ByzanceClient::get_max_stack() * 100)/ByzanceClient::get_stack_size();
			if(tmp32<70){
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32<90){
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			html_out+=_buffer;
			sprintf(_buffer, "max_stack = %d (%d  %%)</div></li>", (int)ByzanceClient::get_max_stack(), (int)tmp32);
			html_out+=_buffer;
			html_out+="</ul>\n";
#endif

#if HTML_SHOW_THREAD_SENDER
			/****************************
			 * SENDER THREAD
			****************************/

			html_out+="<h2>SENDER thread overview</h2>\n";
			html_out+="<ul>\n";

			/*
			 * sender stack size
			 */
			sprintf(_buffer, "<li>stack_size = %d</li>\n", (int)Sender::get_stack_size());
			html_out+=_buffer;

			/*
			 * sender free stack
			 */
			// tady jsou rovnitka naopak, protoze cim vic free, tim lip
			tmp32 = (Sender::get_free_stack() * 100)/Sender::get_stack_size();
			if(tmp32<30){
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			} else if (tmp32<70){
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			}
			html_out+=_buffer;
			sprintf(_buffer, "free_stack = %d (%d  %%)</div></li>\n", (int)Sender::get_free_stack(), (int)tmp32);
			html_out+=_buffer;

			/*
			 * sender used stack
			 */
			tmp32 = (Sender::get_used_stack() * 100)/Sender::get_stack_size();
			if(tmp32<70){
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32<90){
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			html_out+=_buffer;
			sprintf(_buffer, "used_stack = %d (%d  %%)</div></li>", (int)Sender::get_used_stack(), (int)tmp32);
			html_out+=_buffer;

			/*
			 * sender max stack
			 */
			tmp32 = (Sender::get_max_stack() * 100)/Sender::get_stack_size();
			if(tmp32<70){
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32<90){
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			html_out+=_buffer;
			sprintf(_buffer, "max_stack = %d (%d  %%)</div></li>", (int)Sender::get_max_stack(), (int)tmp32);
			html_out+=_buffer;
			html_out+="</ul>\n";
#endif

#if HTML_SHOW_THREAD_HTTP
			/****************************
			 * HTTP SERVER THREAD
			 ****************************/

			html_out+="<h2>HTTP thread overview</h2>\n";
			html_out+="<ul>\n";

			/*
			 * server stack size
			 */
			sprintf(_buffer, "<li>stack_size = %d</li>\n", (int)YodaG2HttpServer::get_stack_size());
			html_out+=_buffer;

			/*
			 * server free stack
			 */
			// tady jsou rovnitka naopak, protoze cim vic free, tim lip
			tmp32 = (YodaG2HttpServer::get_free_stack() * 100)/YodaG2HttpServer::get_stack_size();
			if(tmp32<30){
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			} else if (tmp32<70){
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			}
			html_out+=_buffer;
			sprintf(_buffer, "free_stack = %d (%d  %%)</div></li>\n", (int)YodaG2HttpServer::get_free_stack(), (int)tmp32);
			html_out+=_buffer;

			/*
			 * server used stack
			 */
			tmp32 = (YodaG2HttpServer::get_used_stack() * 100)/YodaG2HttpServer::get_stack_size();
			if(tmp32<70){
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32<90){
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			html_out+=_buffer;
			sprintf(_buffer, "used_stack = %d (%d  %%)</div></li>", (int)YodaG2HttpServer::get_used_stack(), (int)tmp32);
			html_out+=_buffer;

			/*
			 * server max stack
			 */
			tmp32 = (YodaG2HttpServer::get_max_stack() * 100)/YodaG2HttpServer::get_stack_size();
			if(tmp32<70){
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32<90){
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			html_out+=_buffer;
			sprintf(_buffer, "max_stack = %d (%d  %%)</div></li>", (int)YodaG2HttpServer::get_max_stack(), (int)tmp32);
			html_out+=_buffer;
			html_out+="</ul>\n";
#endif

#if HTML_SHOW_THREAD_WIFI
			/****************************
			 * WIFI THREAD
			 ****************************/

			html_out+="<h2>WIFI thread overview</h2>\n";

			if(_netsource==NETSOURCE_WIFI){

				/*
				 * WIFI communication part
				 */
				html_out+="<h3>Communication part</h3>\n";
				html_out+="<ul>\n";

				/*
				 * WIFI communication stack size
				 */
				sprintf(_buffer, "<li>stack_size = %d</li>\n", (int)_wifi->get_stack_size_communication());
				html_out+=_buffer;

				/*
				 * WIFI communication free stack
				 */
				// tady jsou rovnitka naopak, protoze cim vic free, tim lip
				tmp32 = (_wifi->get_free_stack_communication() * 100)/_wifi->get_stack_size_communication();
				if(tmp32<30){
					// červená
					sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
				} else if (tmp32<70){
					// oranžová
					sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
				} else {
					// zelená
					sprintf(_buffer, "<li><div style=\"color:#006400\">");
				}
				html_out+=_buffer;
				sprintf(_buffer, "free_stack = %d (%d  %%)</div></li>\n", (int)_wifi->get_free_stack_communication(), (int)tmp32);
				html_out+=_buffer;

				/*
				 * WIFI communication used stack
				 */
				tmp32 = (_wifi->get_used_stack_communication() * 100)/_wifi->get_stack_size_communication();
				if(tmp32<70){
					// zelená
					sprintf(_buffer, "<li><div style=\"color:#006400\">");
				} else if (tmp32<90){
					// oranžová
					sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
				} else {
					// červená
					sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
				}
				html_out+=_buffer;
				sprintf(_buffer, "used_stack = %d (%d  %%)</div></li>", (int)_wifi->get_used_stack_communication(), (int)tmp32);
				html_out+=_buffer;

				/*
				 * WIFI communication max stack
				 */
				tmp32 = (_wifi->get_max_stack_communication() * 100)/_wifi->get_stack_size_communication();
				if(tmp32<70){
					// zelená
					sprintf(_buffer, "<li><div style=\"color:#006400\">");
				} else if (tmp32<90){
					// oranžová
					sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
				} else {
					// červená
					sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
				}
				html_out+=_buffer;
				sprintf(_buffer, "max_stack = %d (%d  %%)</div></li>", (int)_wifi->get_max_stack_communication(), (int)tmp32);
				html_out+=_buffer;
				html_out+="</ul>\n";

				/*
				 * WIFI logic part
				 */
				html_out+="<h3>Logic part</h3>\n";
				html_out+="<ul>\n";

				/*
				 * WIFI logic stack size
				 */
				sprintf(_buffer, "<li>stack_size = %d</li>\n", (int)_wifi->get_stack_size_logic());
				html_out+=_buffer;

				/*
				 * WIFI logic free stack
				 */
				// tady jsou rovnitka naopak, protoze cim vic free, tim lip
				tmp32 = (_wifi->get_free_stack_logic() * 100)/_wifi->get_stack_size_logic();
				if(tmp32<30){
					// červená
					sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
				} else if (tmp32<70){
					// oranžová
					sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
				} else {
					// zelená
					sprintf(_buffer, "<li><div style=\"color:#006400\">");
				}
				html_out+=_buffer;
				sprintf(_buffer, "free_stack = %d (%d  %%)</div></li>\n", (int)_wifi->get_free_stack_logic(), (int)tmp32);
				html_out+=_buffer;

				/*
				 * WIFI logic used stack
				 */
				tmp32 = (_wifi->get_used_stack_logic() * 100)/_wifi->get_stack_size_logic();
				if(tmp32<70){
					// zelená
					sprintf(_buffer, "<li><div style=\"color:#006400\">");
				} else if (tmp32<90){
					// oranžová
					sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
				} else {
					// červená
					sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
				}
				html_out+=_buffer;
				sprintf(_buffer, "used_stack = %d (%d  %%)</div></li>", (int)_wifi->get_used_stack_logic(), (int)tmp32);
				html_out+=_buffer;

				/*
				 * WIFI logic max stack
				 */
				tmp32 = (_wifi->get_max_stack_logic() * 100)/_wifi->get_stack_size_logic();
				if(tmp32<70){
					// zelená
					sprintf(_buffer, "<li><div style=\"color:#006400\">");
				} else if (tmp32<90){
					// oranžová
					sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
				} else {
					// červená
					sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
				}
				html_out+=_buffer;
				sprintf(_buffer, "max_stack = %d (%d  %%)</div></li>", (int)_wifi->get_max_stack_logic(), (int)tmp32);
				html_out+=_buffer;
				html_out+="</ul>\n";

			} else if(_netsource == NETSOURCE_ETHERNET) {
				html_out+="available only if wifi is enabled";
			}


#endif /* HTML_SHOW_THREAD_WIFI */

			html_out+="</body></html>";

			send_response(HTTP_200_OK, html_out);

		/************************************************
		 * FAVICON
		 ************************************************/
		} else if(wifidata.compare(0, 22, "GET /favicon.ico HTTP/") == 0){

			ByzanceLogger::info("http: requesting favicon\n");

			send_response(HTTP_404_NOT_FOUND, html_out);

		/************************************************
		 * INFO
		 ************************************************/
		} else if(wifidata.compare(0, 15, "GET /info HTTP/") == 0){

			ByzanceLogger::info("http: requesting info\n");

			// vyrobim odpoved
			html_out+="<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out+=menu;
			html_out+="<h1>Info</h1>";

			html_out+="<h2>General</h2>\n";
			html_out+="<ul>\n";
			char mac_addr[64];
			get_mac_address(mac_addr);
			html_out+="<li>mac_address=";
			html_out+=mac_addr;
			html_out+="</li>\n";
			html_out+="<li>full_id=";
			html_out+=ByzanceCore::_fullID;
			html_out+="</li>\n";
			html_out+="</ul>\n";

			html_out+="<h2>Normal broker</h2>\n";
			html_out+="<ul>\n";
			YodaG2HttpServer::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_HOSTNAME, _buffer, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_HOSTNAME);
			html_out+="<li>normal_mqtt_hostname=";
			html_out+=_buffer;
			html_out+="</li>\n";
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PORT, &tmp32, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PORT);
			html_out+="<li>normal_mqtt_port=";
			sprintf(_buffer, "%d", (int)tmp32);
			html_out+=_buffer;
			html_out+="</li>\n";
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_USERNAME, _buffer, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_USERNAME);
			html_out+="<li>normal_mqtt_username=";
			html_out+=_buffer;
			html_out+="</li>\n";
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PASSWORD, _buffer, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PASSWORD);
			html_out+="<li>normal_mqtt_password=";
			html_out+=_buffer;
			html_out+="</li>\n";
			html_out+="</ul>\n";

			html_out+="<h2>Backup broker</h2>\n";
			html_out+="<ul>\n";
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_HOSTNAME, _buffer, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_HOSTNAME);
			html_out+="<li>backup_mqtt_hostname=";
			html_out+=_buffer;
			html_out+="</li>\n";
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_PORT, &tmp32, EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_PORT);
			html_out+="<li>backup_mqtt_port=";
			sprintf(_buffer, "%d", (int)tmp32);
			html_out+=_buffer;
			html_out+="</li>\n";
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_USERNAME, _buffer, EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_USERNAME);
			html_out+="<li>backup_mqtt_username=";
			html_out+=_buffer;
			html_out+="</li>\n";
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_PASSWORD, _buffer, EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_PASSWORD);
			html_out+="<li>backup_mqtt_password=";
			html_out+=_buffer;
			html_out+="</li>\n";
			html_out+="</ul>\n";

			html_out+="<h2>Wifi</h2>\n";
			html_out+="<ul>\n";
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_SSID, _buffer, EXTMEM_SIZEOF_WIFI_SSID);
			html_out+="<li>wifi_ssid=";
			html_out+=_buffer;
			html_out+="</li>\n";
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_PASSWORD, _buffer, EXTMEM_SIZEOF_WIFI_PASSWORD);
			html_out+="<li>wifi_password=";
			html_out+=_buffer;
			html_out+="</li>\n";
			html_out+="</ul>\n";

			html_out+="<h2>Other</h2>\n";
			html_out+="<ul>\n";
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_REPORT, &tmp32, EXTMEM_SIZEOF_BOOTLOADER_REPORT);
			html_out+="<li>bootloader_report=";
			sprintf(_buffer, "%d", (int)tmp32);
			html_out+=_buffer;
			html_out+="</li>\n";
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &tmp32, EXTMEM_SIZEOF_AUTOBACKUP);
			html_out+="<li>autobackup=";
			sprintf(_buffer, "%d", (int)tmp32);
			html_out+=_buffer;
			html_out+="</li>\n";
			html_out+="</ul>\n";

			html_out+="</ul>\n";
			html_out+="</body></html>";

			send_response(HTTP_200_OK, html_out);

		/************************************************
		 * DEVICES
		 ************************************************/
		} else if(wifidata.compare(0, 18, "GET /devices HTTP/") == 0){

			ByzanceLogger::info("http: requesting devices\n");

			// vyrobim odpoved
			html_out+="<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out+=menu;
			html_out+="<h1>Devices</h1>";

			uint32_t cnt = 0;
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &cnt, EXTMEM_SIZEOF_DEVLIST_COUNTER);
			html_out+="Devices in Yoda:\n";
			device_item_struct tmp_dev;
			if(cnt==0){
				html_out+=("devlist is empty\n");
			} else {
				html_out+="<ol start = \"0\">";
				// vypise ulozene zarizeni z extmem
				for(uint32_t i = 0; i<cnt; i++){
					_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + i*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));
					sprintf(_buffer, "<li>%s, itf=%d, saved=%d, state=%d, timeout_cnt = %d</li>\n", tmp_dev.full_id, tmp_dev.itf, tmp_dev.saved, tmp_dev.state, tmp_dev.timeout_cnt);
					html_out+=_buffer;
				}
				html_out+="</ol>";
			}

			html_out+="</body></html>";

			send_response(HTTP_200_OK, html_out);

		/************************************************
		 * INPUTS
		 ************************************************/
		} else if(wifidata.compare(0, 17, "GET /inputs HTTP/") == 0){

			ByzanceLogger::info("http: requesting inputs\n");

			// vyrobim odpoved
			html_out+="<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out+=menu;
			html_out+="<h1>Inputs</h1>";
			html_out+="<h2>Digital</h2>";

			if(ByzanceCore::_digitalInputs->size()){
				sprintf(_buffer, "There are %d registered digital inputs:\n", ByzanceCore::_digitalInputs->size());
				html_out+=_buffer;
				html_out+="<ol start=\"0\">";
				for(unsigned int i=0; i<ByzanceCore::_digitalInputs->size(); i++) {
					sprintf(_buffer, "<li>Digital input: %s, value = %d</li>\n", (*ByzanceCore::_digitalInputs)[i].get_name(), (*ByzanceCore::_digitalInputs)[i].get_last_value());
					html_out+=_buffer;
				}
				html_out+="</ol>";
			} else {
				html_out+="There are no registered digital inputs";
			}

			html_out+="<h2>Analog</h2>";
			if(ByzanceCore::_analogInputs->size()){
				sprintf(_buffer, "There are %d registered analog inputs:\n", ByzanceCore::_analogInputs->size());
				html_out+=_buffer;
				html_out+="<ol start=\"0\">";
				for(unsigned int i=0; i<ByzanceCore::_analogInputs->size(); i++) {
					sprintf(_buffer, "<li>Analog input: %s, value = %f</li>\n", (*ByzanceCore::_analogInputs)[i].getName(), (*ByzanceCore::_analogInputs)[i].getLastValue());
					html_out+=_buffer;
				}
				html_out+="</ol>";
			} else {
				html_out+="There are no registered analog inputs";
			}

			html_out+="<h2>Message</h2>";
			if(ByzanceCore::_messageInputs->size()){
				sprintf(_buffer, "There are %d registered message inputs:\n", ByzanceCore::_messageInputs->size());
				html_out+=_buffer;
				html_out+="<ol start=\"0\">";
				for(unsigned int i=0; i<ByzanceCore::_messageInputs->size(); i++) {
					sprintf(_buffer, "<li>Message input: %s</li>\n", (*ByzanceCore::_messageInputs)[i].get_name());
					html_out+=_buffer;
				}
				html_out+="</ol>";
			} else {
				html_out+="There are no registered message inputs";
			}

			html_out+="</body></html>";

			send_response(HTTP_200_OK, html_out);

		/************************************************
		 * SETTINGS
		 ************************************************/
		} else if(wifidata.compare(0, 19, "GET /settings HTTP/") == 0){

			ByzanceLogger::info("http: requesting settings\n");

			// vyrobim odpoved
			html_out+="<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out+=menu;
			html_out+="<h1>Settings</h1>";

			/*
			 * normal broker
			 */
			html_out+="<fieldset>";
			html_out+="<legend>Normal broker</legend>";
			html_out+="<form action=\"/settings-normal-broker\" method=\"post\">";

			html_out+="<input type=\"text\" name=\"normal_broker_hostname\" value=\"";
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_HOSTNAME, _buffer, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_HOSTNAME);
			html_out+=_buffer;
			html_out+="\"><br>";

			html_out+="<input type=\"text\" name=\"normal_broker_port\" value=\"";
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PORT, &tmp32, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PORT);
			sprintf(_buffer, "%d", (int)tmp32);
			html_out+=_buffer;
			html_out+="\"><br>";

			html_out+="<input type=\"text\" name=\"normal_broker_username\" value=\"";
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_USERNAME, _buffer, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_USERNAME);
			html_out+=_buffer;
			html_out+="\"><br>";

			html_out+="<input type=\"text\" name=\"normal_broker_password\" value=\"";
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PASSWORD, _buffer, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PASSWORD);
			html_out+=_buffer;
			html_out+="\"><br>";

			html_out+="<br>";
			html_out+="<input type=\"submit\" value=\"Odeslat\">";
			html_out+="</form>";
			html_out+="</fieldset>";

			html_out+="<br>";

			/*
			 * backup broker
			 */
			html_out+="<fieldset>";
			html_out+="<legend>Backup broker</legend>";
			html_out+="<form action=\"/settings-backup-broker\" method=\"post\">";

			html_out+="<input type=\"text\" name=\"backup_broker_hostname\" value=\"";
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_HOSTNAME, _buffer, EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_HOSTNAME);
			html_out+=_buffer;
			html_out+="\"><br>";

			html_out+="<input type=\"text\" name=\"backup_broker_port\" value=\"";
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_PORT, &tmp32, EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_PORT);
			sprintf(_buffer, "%d", (int)tmp32);
			html_out+=_buffer;
			html_out+="\"><br>";

			html_out+="<input type=\"text\" name=\"backup_broker_username\" value=\"";
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_USERNAME, _buffer, EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_USERNAME);
			html_out+=_buffer;
			html_out+="\"><br>";

			html_out+="<input type=\"text\" name=\"backup_broker_password\" value=\"";
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_PASSWORD, _buffer, EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_PASSWORD);
			html_out+=_buffer;
			html_out+="\"><br>";

			html_out+="<br>";
			html_out+="<input type=\"submit\" value=\"Odeslat\">";
			html_out+="</form>";
			html_out+="</fieldset>";

			html_out+="<br>";

			/*
			 * wifi settings
			 */
			html_out+="<fieldset>";
			html_out+="<legend>Wifi settings</legend>";
			html_out+="<form action=\"/settings-wifi\" method=\"post\">";

			html_out+="<input type=\"text\" name=\"wifi_ssid\" value=\"";
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_SSID, _buffer, EXTMEM_SIZEOF_WIFI_SSID);
			html_out+=_buffer;
			html_out+="\"><br>";

			html_out+="<input type=\"text\" name=\"wifi_pass\" value=\"";
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_PASSWORD, _buffer, EXTMEM_SIZEOF_WIFI_PASSWORD);
			html_out+=_buffer;
			html_out+="\"><br>";

			html_out+="<br>";
			html_out+="<input type=\"submit\" value=\"Odeslat\">";
			html_out+="</form>";
			html_out+="</fieldset>";

			html_out+="<br>";

			/*
			 * klikatka
			 */
			html_out+="<fieldset>";
			html_out+="<legend>Other</legend>";
			html_out+="<form action=\"/settings-other\" method=\"post\">";

			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_REPORT, &tmp32, EXTMEM_SIZEOF_BOOTLOADER_REPORT);
			html_out+="Bootloader report <input type=\"checkbox\" name=\"bootloader_report\" ";
			if(tmp32){
				html_out+="checked";
			}
			html_out+="><br>";

			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &tmp32, EXTMEM_SIZEOF_AUTOBACKUP);
			html_out+="Autobackup <input type=\"checkbox\" name=\"autobackup\" ";
			if(tmp32){
				html_out+="checked";
			}
			html_out+="><br>";

			html_out+="<br>";
			html_out+="<input type=\"submit\" value=\"Odeslat\">";
			html_out+="</form>";
			html_out+="</fieldset>";

			html_out+="</body></html>";

			send_response(HTTP_200_OK, html_out);

		/************************************************
		 * SETTINGS - normal broker
		 ************************************************/
		} else if(wifidata.compare(0, 28, "POST /settings-normal-broker HTTP/") == 0){

			ByzanceLogger::info("http: handling settings-normal-broker form\n");

			// vyrobim odpoved
			html_out+="<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out+=menu;
			html_out+="<p>Normal broker is set. <a href=\"/settings\">Back to settings.</a></p>";

			html_out+="</body></html>";

			send_response(HTTP_200_OK, html_out);

		/************************************************
		 * SETTINGS - backup broker
		 ************************************************/
		} else if(wifidata.compare(0, 28, "POST /settings-backup-broker HTTP/") == 0){

			ByzanceLogger::info("http: handling settings-backup-broker form\n");

			// vyrobim odpoved
			html_out+="<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out+=menu;
			html_out+="<p>Backup broker is set. <a href=\"/settings\">Back to settings.</a></p>";

			html_out+="</body></html>";

			send_response(HTTP_200_OK, html_out);

		/************************************************
		 * SETTINGS - wifi form handling
		 ************************************************/
		} else if(wifidata.compare(0, 25, "POST /settings-wifi HTTP/") == 0){

			ByzanceLogger::info("http: handling settings-wifi form\n");

			// vyrobim odpoved
			html_out+="<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out+=menu;
			html_out+="<p>Wifi is set. <a href=\"/settings\">Back to settings.</a></p>";

			html_out+="</body></html>";

			send_response(HTTP_200_OK, html_out);

		/************************************************
		 * SETTINGS - other handling
		 ************************************************/
		} else if(wifidata.compare(0, 25, "POST /settings-other HTTP/") == 0){

			ByzanceLogger::info("http: handling settings-other form\n");

			// vyrobim odpoved
			html_out+="<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out+=menu;
			html_out+="<p>Options are set. <a href=\"/settings\">Back to settings.</a></p>";

			html_out+="</body></html>";

			send_response(HTTP_200_OK, html_out);

		} else {

			ByzanceLogger::error("http: E404\n");

			// vyrobim odpoved
			html_out+="<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out+=menu;
			html_out+="<h1>ERROR 404 - Not Found</h1>";
			html_out+="Neco je spatne";
			html_out+="</body></html>";

			send_response(HTTP_404_NOT_FOUND, html_out);

		}

		//ByzanceLogger::debug("http: close connection\n");
		if(YodaG2HttpServer::_netsource == NETSOURCE_ETHERNET){
			_http_socket->close();
		}

		html_out.clear();

		Thread::wait(10);
	}
}

void YodaG2HttpServer::send_response(HttpErrorCodes_TypeDef code, string& data){

    if(code==HTTP_200_OK){
    	sprintf(_buffer, "HTTP/1.1 200 OK\r\nContent-Length: %d\r\nContent-Type: text/html\r\nConnection: Close\r\n\r\n", data.length());
    } else if (code==HTTP_404_NOT_FOUND){
    	// vyrobim hlavicku
    	sprintf(_buffer, "HTTP/1.1 404 Not Found\r\nContent-Length: %d\r\nContent-Type: text/html\r\nConnection: Close\r\n\r\n", data.length());
    } else {
    	return;
    }

    ByzanceLogger::debug("http: responding HEADER=%d bytes, DATA=%d bytes\n", strlen(_buffer), data.size());

    // hlavicka se prilepi pred data
    data = _buffer + data;

    // posle se odpoved
    if(YodaG2HttpServer::_netsource == NETSOURCE_ETHERNET){
    	_http_socket->send((char*)data.data(), data.size());
    } else if(YodaG2HttpServer::_netsource == NETSOURCE_WIFI){
    	_wifi->write(SOCKET_HTTP, data);
    }

}

uint32_t YodaG2HttpServer::get_stack_size(void) {
	return _thread_http->stack_size();
}

uint32_t YodaG2HttpServer::get_free_stack(void) {
	return _thread_http->free_stack();
}

uint32_t YodaG2HttpServer::get_used_stack(void) {
	return _thread_http->used_stack();
}

uint32_t YodaG2HttpServer::get_max_stack(void) {
	return _thread_http->max_stack();
}


#endif /* TARGET_BYZANCE_YODAG2 */
