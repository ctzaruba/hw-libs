#if defined(TARGET_BYZANCE_YODAG2) || \
    defined(TARGET_BYZANCE_YODAG3E)

#include "YODA_HttpServer.h"

/*
 * Pointery na fyzickou vrstvu wifiny a ethernetu a prepinac, kterym reknu, co se ma pouzit
 */
NetworkInterface*		YODAHttpServer::_itf;
Netsource_t 			YODAHttpServer::_netsource;

TCPSocket*				YODAHttpServer::_http_socket;
TCPServer*				YODAHttpServer::_http_server;
ExtMem*					YODAHttpServer::_extmem;

char*					YODAHttpServer::_buffer;

/*
 * Threads
 */
Thread*					YODAHttpServer::_thread_http;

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

void YODAHttpServer::init_itf(NetworkInterface* itf) {
	YODAHttpServer::_itf = itf;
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

	if (_http_socket == NULL) {
		_http_socket = new TCPSocket(_itf);
	}

	if (_http_server == NULL) {
		_http_server = new TCPServer(_itf);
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
	_http_server->set_blocking(true);
	_http_server->set_timeout(2000);

	_http_server->sigio(&_state_changed);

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

	string wifidata;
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

			if (YODAHttpServer::_netsource == NETSOURCE_ETHERNET) {

				/*
				 * Pokusi se zjistit, jestli je na ETH nejaky pozadavek a pripadne ho vyzvedne
				 */
				Timer tim;
				tim.start();

				rc = _http_server->accept(_http_socket);
				if (!rc) {
					//SERVER_ERROR("http: ETH ma neco noveho\n");
					//zdroj_pozadavku = 1;

					Thread::wait(1);

					rc = _http_socket->recv(_buffer, 1023);

					SERVER_ERROR("http: request rcvd in %d ms\n", tim.read_ms());

					if (rc > 0) {
						wifidata.assign(_buffer, rc);
						goto html_parse;
					} else if (rc == 0) {
						SERVER_ERROR("http: ETH recieved buffer is empty.\n");
						goto connection_wait;
					} else if (rc < 0) {
						SERVER_ERROR("http: ETH client read failed (error=%d).\n", rc);
						goto connection_wait;
					}

					//Thread::wait(10);
				}

			}

#if defined(TARGET_BYZANCE_YODAG2)

			/*
			 * Pokusi se zjistit, jestli je na WIFI nejaky pozadavek a pripadne ho vyzvedne
			 */
			else if (YODAHttpServer::_netsource == NETSOURCE_WIFI) {

				Thread::wait(1);

				if(_wifi->readable(SOCKET_HTTP)){
					SERVER_ERROR("http: WIFI is readable\n");
					rc = _wifi->read(SOCKET_HTTP, _buffer, 1023);

					if (rc > 0) {
						wifidata.assign(_buffer, rc);
						goto html_parse;
					} else if (rc == 0) {
						SERVER_ERROR("http: WIFI recieved buffer is empty.\n");
						goto connection_wait;
					} else if (rc < 0) {
						SERVER_ERROR("http: WIFI client read failed (error=%d).\n", rc);
						goto connection_wait;
					}
				}
			}
#endif
		}

		html_parse:

		/*
		 * Zobrazím request
		 */

		SERVER_DEBUG("http: received REQUEST = %d bytes from ", wifidata.length());
		if (YODAHttpServer::_netsource == NETSOURCE_ETHERNET) {
			SERVER_DEBUG("ETH\n");
		} else if (YODAHttpServer::_netsource == NETSOURCE_WIFI) {
			SERVER_DEBUG("WIFI\n");
		}

		/************************************************
		 * ROOT
		 ************************************************/
		if (wifidata.compare(0, 11, "GET / HTTP/") == 0) {

			SERVER_INFO("http: requesting root\n");

			// vyrobim odpoved
			html_out += "<html><head><title>Byzance Yoda G2</title></head><body>";

			html_out += "<script>setTimeout(function(){window.location.reload(1);}, 1000);</script>";

			html_out += menu;

			html_out += "<h1>Root</h1>";

			html_out += "<div style=\"color:#FF0000\">Note: this page is self-refreshing every second</div>";

			html_out += "<h2>Connection</h2>";

			if (YODAHttpServer::_netsource == NETSOURCE_ETHERNET) {
				html_out += "ETHERNET";
			} else if (YODAHttpServer::_netsource == NETSOURCE_WIFI) {
				html_out += "WIFI";
			}

			html_out += "<h2>State</h2>";
			switch(ByzanceCore::state){
				case STATE_RUNNING:
					html_out += "<div style=\"color:green; font-size:20px\">running</div>";
					break;
				case STATE_BACKUP_PREPARE:
					html_out += "<div style=\"color:blue; font-size:20px\">backup prepare</div>";
					break;
				case STATE_BACKUP_PERFORM:
					html_out += "<div style=\"color:blue; font-size:20px\">backup perform</div>";
					break;
				case STATE_BACKUP_FINISH:
					html_out += "<div style=\"color:blue; font-size:20px\">backup finish</div>";
					break;
				case STATE_BUFFER_ERASE:
					html_out += "<div style=\"color:orange; font-size:20px\">buffer erase</div>";
					break;
				case STATE_BUFFER_UPLOAD:
					html_out += "<div style=\"color:orange; font-size:20px\">buffer upload</div>";
					break;
			}

			html_out += "<h2>Timestamp</h2>";

			html_out += "<h2>Restart</h2>";
			html_out += "pending:";
			html_out+="<ul>\n";
			if(ByzanceCore::restart_pending){
				html_out += "<li><div style=\"color:green\">true</div></li>";
			} else {
				html_out += "<li><div style=\"color:red\">false</div></li>";
			}
			html_out+="</ul>\n";

			html_out += "counter:<ul><li>\n";
			sprintf(_buffer, "%d\n", (int)ByzanceCore::restart_sec);
			html_out += _buffer;
			html_out += "</li></ul>";


			html_out += "</body></html>";

			_send_response(HTTP_200_OK, html_out);

			/************************************************
			 * VERSION
			 ************************************************/
		} else if (wifidata.compare(0, 18, "GET /version HTTP/") == 0) {

			SERVER_INFO("http: requesting version\n");

			// vyrobim odpoved
			html_out += "<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out += menu;
			html_out += "<h1>Version</h1>";

			struct_binary tmp_bin;

			// firmware
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &tmp_bin, sizeof(struct_binary));
			html_out+="<h2>Firmware version</h2>\n";
			html_out+="<ul>\n";
			sprintf(_buffer, "<li>version: %c%u.%u.%u</li>\n", (char)tmp_bin.version_name, (unsigned int)tmp_bin.version_major, (unsigned int)tmp_bin.version_minor, (unsigned int)tmp_bin.version_patch);
			html_out+=_buffer;
			sprintf(_buffer,"<li>size: %u</li>\n", (unsigned int)tmp_bin.size);
			html_out+=_buffer;
			sprintf(_buffer,"<li>crc: 0x%08X</li>\n", (unsigned int)tmp_bin.crc);
			html_out+=_buffer;
			sprintf(_buffer,"<li>timestamp: %u</li>\n", (unsigned int)tmp_bin.timestamp);
			html_out+=_buffer;
			sprintf(_buffer,"<li>build_id: %s</li>\n", (char*)tmp_bin.build_id);
			html_out+=_buffer;
			sprintf(_buffer,"<li>name: %s</li>\n", (char*)tmp_bin.name);
			html_out+=_buffer;
			html_out+="</ul>\n";

			// backup
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &tmp_bin, sizeof(struct_binary));
			html_out+="<h2>Backup version</h2>\n";
			html_out+="<ul>\n";
			sprintf(_buffer, "<li>version: %c%u.%u.%u</li>\n", (char)tmp_bin.version_name, (unsigned int)tmp_bin.version_major, (unsigned int)tmp_bin.version_minor, (unsigned int)tmp_bin.version_patch);
			html_out+=_buffer;
			sprintf(_buffer,"<li>size: %u</li>\n", (unsigned int)tmp_bin.size);
			html_out+=_buffer;
			sprintf(_buffer,"<li>crc: 0x%08X</li>\n", (unsigned int)tmp_bin.crc);
			html_out+=_buffer;
			sprintf(_buffer,"<li>timestamp: %u</li>\n", (unsigned int)tmp_bin.timestamp);
			html_out+=_buffer;
			sprintf(_buffer,"<li>build_id: %s</li>\n", (char*)tmp_bin.build_id);
			html_out+=_buffer;
			sprintf(_buffer,"<li>name: %s</li>\n", (char*)tmp_bin.name);
			html_out+=_buffer;
			html_out+="</ul>\n";

			// bootloader
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER, &tmp_bin, sizeof(struct_binary));
			html_out+="<h2>Bootloader version</h2>";
			html_out+="<ul>\n";
			sprintf(_buffer, "<li>version: %c%u.%u.%u</li>\n", (char)tmp_bin.version_name, (unsigned int)tmp_bin.version_major, (unsigned int)tmp_bin.version_minor, (unsigned int)tmp_bin.version_patch);
			html_out+=_buffer;
			sprintf(_buffer,"<li>size: %u</li>\n", (unsigned int)tmp_bin.size);
			html_out+=_buffer;
			sprintf(_buffer,"<li>crc: 0x%08X</li>\n", (unsigned int)tmp_bin.crc);
			html_out+=_buffer;
			sprintf(_buffer,"<li>timestamp: %u</li>\n", (unsigned int)tmp_bin.timestamp);
			html_out+=_buffer;
			sprintf(_buffer,"<li>build_id: %s</li>\n", (char*)tmp_bin.build_id);
			html_out+=_buffer;
			sprintf(_buffer,"<li>name: %s</li>\n", (char*)tmp_bin.name);
			html_out+=_buffer;
			html_out+="</ul>\n";

			// buffer
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &tmp_bin, sizeof(struct_binary));
			html_out+="<h2>Buffer version</h2>";
			html_out+="<ul>\n";
			sprintf(_buffer, "<li>version: %c%u.%u.%u</li>\n", (char)tmp_bin.version_name, (unsigned int)tmp_bin.version_major, (unsigned int)tmp_bin.version_minor, (unsigned int)tmp_bin.version_patch);
			html_out+=_buffer;
			sprintf(_buffer,"<li>size: %u</li>\n", (unsigned int)tmp_bin.size);
			html_out+=_buffer;
			sprintf(_buffer,"<li>crc: 0x%08X</li>\n", (unsigned int)tmp_bin.crc);
			html_out+=_buffer;
			sprintf(_buffer,"<li>timestamp: %u</li>\n", (unsigned int)tmp_bin.timestamp);
			html_out+=_buffer;
			sprintf(_buffer,"<li>build_id: %s</li>\n", (char*)tmp_bin.build_id);
			html_out+=_buffer;
			sprintf(_buffer,"<li>name: %s</li>\n", (char*)tmp_bin.name);
			html_out+=_buffer;
			html_out+="</ul>\n";

			struct_wifi_module tmp_wifi;
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_MODULE, &tmp_wifi, sizeof(struct_wifi_module));

			html_out+="<h2>WIFI module</h2>";
			html_out+="<ul>\n";

			html_out+="<li>mac: ";
			html_out+=tmp_wifi.mac;
			html_out+="</li>\n";

			sprintf(_buffer, "<li>firmware: %c%d.%d.%d</li>\n", tmp_wifi.firmware_name, tmp_wifi.firmware_major, tmp_wifi.firmware_minor, tmp_wifi.firmware_patch);
			html_out+=_buffer;

			sprintf(_buffer, "<li>espid: 0x%08X</li>\n", (unsigned int)tmp_wifi.espid);
			html_out+=_buffer;

			sprintf(_buffer, "<li>flashid: 0x%08X</li>\n", (unsigned int)tmp_wifi.flashid);
			html_out+=_buffer;

			sprintf(_buffer, "<li>flashsize: %d (B)</li>\n", (unsigned int)tmp_wifi.flashsize);
			html_out+=_buffer;

			sprintf(_buffer, "<li>flashspeed: %d (Hz)</li>\n", (unsigned int)tmp_wifi.flashspeed);
			html_out+=_buffer;

			html_out += "</ul>\n";

			html_out += "</body></html>";

			_send_response(HTTP_200_OK, html_out);

			/************************************************
			 * THREADS
			 ************************************************/
		} else if (wifidata.compare(0, 18, "GET /threads HTTP/") == 0) {

			SERVER_INFO("http: requesting threads\n");

			// vyrobim odpoved
			html_out += "<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out += "<script>setTimeout(function(){window.location.reload(1);}, 1000);</script>";
			html_out += menu;
			html_out += "<h1>Threads</h1>";

			html_out += "<div style=\"color:#FF0000\">Note: this page is self-refreshing every second</div>";

			/*
			 * CPU load
			 */

			html_out +="<h2>CPU load</h2>";
			if(ByzanceCore::cpu_load<50){
				// zelená
				html_out+= "<div style=\"color:#006400; font-size:50px\">";
			} else if (ByzanceCore::cpu_load > 90) {
				// červená
				html_out+="<div style=\"color:#FF0000; font-size:50px\">";
			} else {
				// oranžová
				html_out+= "<div style=\"color:#FFA500; font-size:50px\">";
			}

			sprintf(_buffer, "%d %%", ByzanceCore::cpu_load);
			html_out += _buffer;
			html_out += "</div>";

#if HTML_SHOW_THREAD_BYZANCE
			/****************************
			 * BYZANCE THREAD
			 ****************************/

			html_out += "<h2>Byzance thread overview</h2>\n";
			html_out += "<ul>\n";

			/*
			 * byzance stack size
			 */
			sprintf(_buffer, "<li>stack_size = %d</li>\n", (int) Byzance::get_stack_size());
			html_out += _buffer;

			/*
			 * byzance free stack
			 */
			// tady jsou rovnitka naopak, protoze cim vic free, tim lip
			tmp32 = (Byzance::get_free_stack() * 100) / Byzance::get_stack_size();
			if (tmp32 < 30) {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			} else if (tmp32 < 70) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			}
			html_out += _buffer;
			sprintf(_buffer, "free_stack = %d (%d  %%)</div></li>", (int) Byzance::get_free_stack(), (int) tmp32);
			html_out += _buffer;

			/*
			 * byzance used stack
			 */
			tmp32 = (Byzance::get_used_stack() * 100) / Byzance::get_stack_size();
			if (tmp32 < 70) {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32 < 90) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			html_out += _buffer;
			sprintf(_buffer, "used_stack = %d (%d  %%)</div></li>", (int) Byzance::get_used_stack(), (int) tmp32);
			html_out += _buffer;

			/*
			 * byzance max stack
			 */
			tmp32 = (Byzance::get_max_stack() * 100) / Byzance::get_stack_size();
			if (tmp32 < 70) {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32 < 90) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			html_out += _buffer;
			sprintf(_buffer, "max_stack = %d (%d  %%)</div></li>", (int) Byzance::get_max_stack(), (int) tmp32);
			html_out += _buffer;

			html_out +="<li>state=";
			get_name_state(Byzance::get_state(), _buffer);
			html_out+=_buffer;
			html_out+="</li>";

			html_out+="<li>priority=";
			get_name_priority(Byzance::get_priority(), _buffer);
			html_out+=_buffer;
			html_out+="</li>";

			html_out += "</ul>\n";
#endif

#if HTML_SHOW_THREAD_CLIENT
			/****************************
			 * CLIENT THREAD
			 ****************************/
			html_out += "<h2>MQTT Client thread overview</h2>\n";
			html_out += "<ul>\n";

			/*
			 * client stack size
			 */
			sprintf(_buffer, "<li>stack_size = %d</li>\n", (int) ByzanceClient::get_stack_size());
			html_out += _buffer;

			/*
			 * client free stack
			 */
			// tady jsou rovnitka naopak, protoze cim vic free, tim lip
			tmp32 = (ByzanceClient::get_free_stack() * 100) / ByzanceClient::get_stack_size();
			if (tmp32 < 30) {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			} else if (tmp32 < 70) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			}
			html_out += _buffer;
			sprintf(_buffer, "free_stack = %d (%d  %%)</div></li>\n", (int) ByzanceClient::get_free_stack(), (int) tmp32);
			html_out += _buffer;

			/*
			 * client used stack
			 */
			tmp32 = (ByzanceClient::get_used_stack() * 100) / ByzanceClient::get_stack_size();
			if (tmp32 < 70) {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32 < 90) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			html_out += _buffer;
			sprintf(_buffer, "used_stack = %d (%d  %%)</div></li>", (int) ByzanceClient::get_used_stack(), (int) tmp32);
			html_out += _buffer;

			/*
			 * client max stack
			 */
			tmp32 = (ByzanceClient::get_max_stack() * 100) / ByzanceClient::get_stack_size();
			if (tmp32 < 70) {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32 < 90) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			html_out += _buffer;
			sprintf(_buffer, "max_stack = %d (%d  %%)</div></li>", (int) ByzanceClient::get_max_stack(), (int) tmp32);
			html_out += _buffer;

			html_out +="<li>state=";
			get_name_state(ByzanceClient::get_state(), _buffer);
			html_out+=_buffer;
			html_out+="</li>";

			html_out+="<li>priority=";
			get_name_priority(ByzanceClient::get_priority(), _buffer);
			html_out+=_buffer;
			html_out+="</li>";

			html_out += "</ul>\n";
#endif

#if HTML_SHOW_THREAD_SENDER
			/****************************
			 * SENDER THREAD
			 ****************************/

			html_out += "<h2>SENDER thread overview</h2>\n";
			html_out += "<ul>\n";

			/*
			 * sender stack size
			 */
			sprintf(_buffer, "<li>stack_size = %d</li>\n", (int) Sender::get_stack_size());
			html_out += _buffer;

			/*
			 * sender free stack
			 */
			// tady jsou rovnitka naopak, protoze cim vic free, tim lip
			tmp32 = (Sender::get_free_stack() * 100) / Sender::get_stack_size();
			if (tmp32 < 30) {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			} else if (tmp32 < 70) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			}
			html_out += _buffer;
			sprintf(_buffer, "free_stack = %d (%d  %%)</div></li>\n", (int) Sender::get_free_stack(), (int) tmp32);
			html_out += _buffer;

			/*
			 * sender used stack
			 */
			tmp32 = (Sender::get_used_stack() * 100) / Sender::get_stack_size();
			if (tmp32 < 70) {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32 < 90) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			html_out += _buffer;
			sprintf(_buffer, "used_stack = %d (%d  %%)</div></li>", (int) Sender::get_used_stack(), (int) tmp32);
			html_out += _buffer;

			/*
			 * sender max stack
			 */
			tmp32 = (Sender::get_max_stack() * 100) / Sender::get_stack_size();
			if (tmp32 < 70) {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32 < 90) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			html_out += _buffer;
			sprintf(_buffer, "max_stack = %d (%d  %%)</div></li>", (int) Sender::get_max_stack(), (int) tmp32);
			html_out += _buffer;

			html_out +="<li>state=";
			get_name_state(Sender::get_thread_state(), _buffer);
			html_out+=_buffer;
			html_out+="</li>";

			html_out+="<li>priority=";
			get_name_priority(Sender::get_priority(), _buffer);
			html_out+=_buffer;
			html_out+="</li>";

			html_out += "</ul>\n";
#endif

#if HTML_SHOW_THREAD_LOWPANBR
			/****************************
			 * LOWPANBR THREAD
			 ****************************/

			html_out += "<h2>LowpanBR thread overview</h2>\n";
			html_out += "<ul>\n";

			/*
			 * sender stack size
			 */
			sprintf(_buffer, "<li>stack_size = %d</li>\n", (int) LowpanBR::get_stack_size());
			html_out += _buffer;

			/*
			 * sender free stack
			 */
			// tady jsou rovnitka naopak, protoze cim vic free, tim lip
			tmp32 = (LowpanBR::get_free_stack() * 100) / LowpanBR::get_stack_size();
			if (tmp32 < 30) {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			} else if (tmp32 < 70) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			}
			html_out += _buffer;
			sprintf(_buffer, "free_stack = %d (%d  %%)</div></li>\n", (int) LowpanBR::get_free_stack(), (int) tmp32);
			html_out += _buffer;

			/*
			 * lowpan used stack
			 */
			tmp32 = (LowpanBR::get_used_stack() * 100) / LowpanBR::get_stack_size();
			if (tmp32 < 70) {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32 < 90) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			html_out += _buffer;
			sprintf(_buffer, "used_stack = %d (%d  %%)</div></li>", (int) LowpanBR::get_used_stack(), (int) tmp32);
			html_out += _buffer;

			/*
			 * lowpan max stack
			 */
			tmp32 = (LowpanBR::get_max_stack() * 100) / LowpanBR::get_stack_size();
			if (tmp32 < 70) {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32 < 90) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			html_out += _buffer;
			sprintf(_buffer, "max_stack = %d (%d  %%)</div></li>", (int) LowpanBR::get_max_stack(), (int) tmp32);
			html_out += _buffer;

			//heap info
			const mem_stat_t* heap_info = LowpanBR::get_heap_info();
			/*
			 * heap size
			 */
			if(heap_info != NULL){
				sprintf(_buffer, "<li>heap_size = %d</li>\n", (int)heap_info->heap_sector_size);
				html_out += _buffer;
				//used heap
				tmp32 = (heap_info->heap_sector_allocated_bytes * 100) / heap_info->heap_sector_size;
				if (tmp32 < 70) {
					// zelená
					sprintf(_buffer, "<li><div style=\"color:#006400\">");
				} else if (tmp32 < 90) {
					// oranžová
					sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
				} else {
					// červená
					sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
				}
				html_out += _buffer;
				sprintf(_buffer, "used_heap = %d (%d  %%)</div></li>", (int) heap_info->heap_sector_allocated_bytes, (int) tmp32);
				html_out += _buffer;
				//used heap
				tmp32 = (heap_info->heap_sector_allocated_bytes_max * 100) / heap_info->heap_sector_size;
				if (tmp32 < 70) {
					// zelená
					sprintf(_buffer, "<li><div style=\"color:#006400\">");
				} else if (tmp32 < 90) {
					// oranžová
					sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
				} else {
					// červená
					sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
				}
				html_out += _buffer;
				sprintf(_buffer, "max_used_heap = %d (%d  %%)</div></li>", (int) heap_info->heap_sector_allocated_bytes_max, (int) tmp32);
				html_out += _buffer;
				sprintf(_buffer, "<li>allocation_failed = %d</li>\n", (int)heap_info->heap_alloc_fail_cnt);
				html_out += _buffer;
				const nat_nwk_statistic_t *nwk_stat = LowpanBR::get_nat_stat();
				sprintf(_buffer, "<li>eth_statistics OK/ERROR = %d/%d</li>\n", nwk_stat->eth_ok,nwk_stat->eth_ok);
				html_out += _buffer;
				sprintf(_buffer, "<li>lowpan_statistics OK/ERROR = %d/%d</li>\n", nwk_stat->lowpan_ok,nwk_stat->lowpan_fail);
				html_out += _buffer;
			}


			html_out +="<li>state=";
			get_name_state(LowpanBR::get_thread_state(), _buffer);
			html_out+=_buffer;
			html_out+="</li>";

			html_out+="<li>priority=";
			get_name_priority(LowpanBR::get_priority(), _buffer);
			html_out+=_buffer;
			html_out+="</li>";

			html_out += "</ul>\n";
#endif

#if HTML_SHOW_THREAD_HTTP
			/****************************
			 * HTTP SERVER THREAD
			 ****************************/

			html_out += "<h2>HTTP thread overview</h2>\n";
			html_out += "<ul>\n";

			/*
			 * server stack size
			 */
			sprintf(_buffer, "<li>stack_size = %d</li>\n", (int) YODAHttpServer::get_stack_size());
			html_out += _buffer;

			/*
			 * server free stack
			 */
			// tady jsou rovnitka naopak, protoze cim vic free, tim lip
			tmp32 = (YODAHttpServer::get_free_stack() * 100) / YODAHttpServer::get_stack_size();
			if (tmp32 < 30) {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			} else if (tmp32 < 70) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			}
			html_out += _buffer;
			sprintf(_buffer, "free_stack = %d (%d  %%)</div></li>\n", (int) YODAHttpServer::get_free_stack(), (int) tmp32);
			html_out += _buffer;

			/*
			 * server used stack
			 */
			tmp32 = (YODAHttpServer::get_used_stack() * 100) / YODAHttpServer::get_stack_size();
			if (tmp32 < 70) {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32 < 90) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			html_out += _buffer;
			sprintf(_buffer, "used_stack = %d (%d  %%)</div></li>", (int) YODAHttpServer::get_used_stack(), (int) tmp32);
			html_out += _buffer;

			/*
			 * server max stack
			 */
			tmp32 = (YODAHttpServer::get_max_stack() * 100) / YODAHttpServer::get_stack_size();
			if (tmp32 < 70) {
				// zelená
				sprintf(_buffer, "<li><div style=\"color:#006400\">");
			} else if (tmp32 < 90) {
				// oranžová
				sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
			} else {
				// červená
				sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
			}
			html_out += _buffer;
			sprintf(_buffer, "max_stack = %d (%d  %%)</div></li>", (int) YODAHttpServer::get_max_stack(), (int) tmp32);
			html_out += _buffer;

			html_out +="<li>state=";
			get_name_state(YODAHttpServer::get_state(), _buffer);
			html_out+=_buffer;
			html_out+="</li>";

			html_out+="<li>priority=";
			get_name_priority(YODAHttpServer::get_priority(), _buffer);
			html_out+=_buffer;
			html_out+="</li>";

			html_out += "</ul>\n";
#endif

#if HTML_SHOW_THREAD_WIFI
			/****************************
			 * WIFI THREAD
			 ****************************/

			html_out += "<h2>WIFI thread overview</h2>\n";

			if (_netsource == NETSOURCE_WIFI) {

				/*
				 * WIFI communication part
				 */
				html_out += "<h3>Communication part</h3>\n";
				html_out += "<ul>\n";

				/*
				 * WIFI communication stack size
				 */
				sprintf(_buffer, "<li>stack_size = %d</li>\n", (int) _wifi->get_stack_size_communication());
				html_out += _buffer;

				/*
				 * WIFI communication free stack
				 */
				// tady jsou rovnitka naopak, protoze cim vic free, tim lip
				tmp32 = (_wifi->get_free_stack_communication() * 100) / _wifi->get_stack_size_communication();
				if (tmp32 < 30) {
					// červená
					sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
				} else if (tmp32 < 70) {
					// oranžová
					sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
				} else {
					// zelená
					sprintf(_buffer, "<li><div style=\"color:#006400\">");
				}
				html_out += _buffer;
				sprintf(_buffer, "free_stack = %d (%d  %%)</div></li>\n", (int) _wifi->get_free_stack_communication(), (int) tmp32);
				html_out += _buffer;

				/*
				 * WIFI communication used stack
				 */
				tmp32 = (_wifi->get_used_stack_communication() * 100) / _wifi->get_stack_size_communication();
				if (tmp32 < 70) {
					// zelená
					sprintf(_buffer, "<li><div style=\"color:#006400\">");
				} else if (tmp32 < 90) {
					// oranžová
					sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
				} else {
					// červená
					sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
				}
				html_out += _buffer;
				sprintf(_buffer, "used_stack = %d (%d  %%)</div></li>", (int) _wifi->get_used_stack_communication(), (int) tmp32);
				html_out += _buffer;

				/*
				 * WIFI communication max stack
				 */
				tmp32 = (_wifi->get_max_stack_communication() * 100) / _wifi->get_stack_size_communication();
				if (tmp32 < 70) {
					// zelená
					sprintf(_buffer, "<li><div style=\"color:#006400\">");
				} else if (tmp32 < 90) {
					// oranžová
					sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
				} else {
					// červená
					sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
				}
				html_out += _buffer;
				sprintf(_buffer, "max_stack = %d (%d  %%)</div></li>", (int) _wifi->get_max_stack_communication(), (int) tmp32);
				html_out += _buffer;

				html_out +="<li>state=";
				get_name_state(_wifi->get_state_communication(), _buffer);
				html_out+=_buffer;
				html_out+="</li>";

				html_out+="<li>priority=";
				get_name_priority(_wifi->get_priority_communication(), _buffer);
				html_out+=_buffer;
				html_out+="</li>";

				html_out += "</ul>\n";

				/*
				 * WIFI logic part
				 */
				html_out += "<h3>Logic part</h3>\n";
				html_out += "<ul>\n";

				/*
				 * WIFI logic stack size
				 */
				sprintf(_buffer, "<li>stack_size = %d</li>\n", (int) _wifi->get_stack_size_logic());
				html_out += _buffer;

				/*
				 * WIFI logic free stack
				 */
				// tady jsou rovnitka naopak, protoze cim vic free, tim lip
				tmp32 = (_wifi->get_free_stack_logic() * 100) / _wifi->get_stack_size_logic();
				if (tmp32 < 30) {
					// červená
					sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
				} else if (tmp32 < 70) {
					// oranžová
					sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
				} else {
					// zelená
					sprintf(_buffer, "<li><div style=\"color:#006400\">");
				}
				html_out += _buffer;
				sprintf(_buffer, "free_stack = %d (%d  %%)</div></li>\n", (int) _wifi->get_free_stack_logic(), (int) tmp32);
				html_out += _buffer;

				/*
				 * WIFI logic used stack
				 */
				tmp32 = (_wifi->get_used_stack_logic() * 100) / _wifi->get_stack_size_logic();
				if (tmp32 < 70) {
					// zelená
					sprintf(_buffer, "<li><div style=\"color:#006400\">");
				} else if (tmp32 < 90) {
					// oranžová
					sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
				} else {
					// červená
					sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
				}
				html_out += _buffer;
				sprintf(_buffer, "used_stack = %d (%d  %%)</div></li>", (int) _wifi->get_used_stack_logic(), (int) tmp32);
				html_out += _buffer;

				/*
				 * WIFI logic max stack
				 */
				tmp32 = (_wifi->get_max_stack_logic() * 100) / _wifi->get_stack_size_logic();
				if (tmp32 < 70) {
					// zelená
					sprintf(_buffer, "<li><div style=\"color:#006400\">");
				} else if (tmp32 < 90) {
					// oranžová
					sprintf(_buffer, "<li><div style=\"color:#FFA500\">");
				} else {
					// červená
					sprintf(_buffer, "<li><div style=\"color:#FF0000\">");
				}
				html_out += _buffer;
				sprintf(_buffer, "max_stack = %d (%d  %%)</div></li>", (int) _wifi->get_max_stack_logic(), (int) tmp32);
				html_out += _buffer;

				html_out +="<li>state=";
				get_name_state(_wifi->get_state_logic(), _buffer);
				html_out+=_buffer;
				html_out+="</li>";

				html_out+="<li>priority=";
				get_name_priority(_wifi->get_priority_logic(), _buffer);
				html_out+=_buffer;
				html_out+="</li>";

				html_out += "</ul>\n";

			} else if (_netsource == NETSOURCE_ETHERNET) {
				html_out += "available only if wifi is enabled";
			}

#endif /* HTML_SHOW_THREAD_WIFI */

			html_out += "</body></html>";

			_send_response(HTTP_200_OK, html_out);

			/************************************************
			 * FAVICON
			 ************************************************/
		} else if (wifidata.compare(0, 22, "GET /favicon.ico HTTP/") == 0) {

			SERVER_INFO("http: requesting favicon\n");

			_send_response(HTTP_404_NOT_FOUND, html_out);

			/************************************************
			 * INFO
			 ************************************************/
		} else if (wifidata.compare(0, 15, "GET /info HTTP/") == 0) {

			SERVER_INFO("http: requesting info\n");

			// vyrobim odpoved
			html_out += "<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out += menu;
			html_out += "<h1>Info</h1>";

			html_out += "<h2>General</h2>\n";
			html_out += "<ul>\n";
			char mac_addr[64];
			get_mac_address(mac_addr);

			html_out+="<li>mac_address=";
			html_out+=mac_addr;
			html_out+="</li>\n";
			html_out+="<li>full_id=";
			html_out+=ByzanceCore::_fullID;
			html_out+="</li>\n";
			html_out+="</ul>\n";

			// load mqtt structure
			struct_mqtt tmp_mqtt;
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));

			html_out+="<h2>Normal broker</h2>\n";
			html_out+="<ul>\n";
			html_out+="<li>normal_mqtt_hostname=";
			html_out+=tmp_mqtt.hostname;
			html_out+="</li>\n";
			html_out+="<li>normal_mqtt_port=";
			sprintf(_buffer, "%d", (unsigned int)tmp_mqtt.port);
			html_out+=_buffer;
			html_out+="</li>\n";
			html_out+="<li>normal_mqtt_username=";
			html_out+=tmp_mqtt.username;
			html_out+="</li>\n";
			html_out+="<li>normal_mqtt_password=";
			html_out+=tmp_mqtt.password;
			html_out+="</li>\n";
			html_out+="</ul>\n";

			// load mqtt structure
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

			html_out+="<h2>Backup broker</h2>\n";
			html_out+="<ul>\n";
			html_out+="<li>backup_mqtt_hostname=";
			html_out+=tmp_mqtt.hostname;
			html_out+="</li>\n";
			html_out+="<li>backup_mqtt_port=";
			sprintf(_buffer, "%d", (unsigned int)tmp_mqtt.port);
			html_out+=_buffer;
			html_out+="</li>\n";
			html_out+="<li>backup_mqtt_username=";
			html_out+=tmp_mqtt.username;
			html_out+="</li>\n";
			html_out+="<li>backup_mqtt_password=";
			html_out+=tmp_mqtt.password;
			html_out+="</li>\n";
			html_out+="</ul>\n";

			struct_wifi_credentials tmp_credentials;
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));

			html_out+="<h2>WIFI credentials</h2>\n";
			html_out+="<ul>\n";
			html_out+="<li>wifi_ssid=";
			html_out+=tmp_credentials.ssid;
			html_out+="</li>\n";
			html_out+="<li>wifi_password=";
			html_out+=tmp_credentials.pass;
			html_out+="</li>\n";
			html_out+="</ul>\n";

			struct_config_yoda config;
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));
			html_out+="<h2>Configuration</h2>\n";
			html_out+="<ul>\n";
			html_out+="<li>bootloader_report=";
			sprintf(_buffer, "%d", (int)config.bootloader_report);
			html_out+=_buffer;
			html_out+="</li>\n";
			html_out+="<li>autobackup=";
			sprintf(_buffer, "%d", (int)config.autobackup);
			html_out+=_buffer;
			html_out+="</li>\n";
			html_out+="</ul>\n";

			html_out += "</ul>\n";
			html_out += "</body></html>";

			_send_response(HTTP_200_OK, html_out);

			/************************************************
			 * DEVICES
			 ************************************************/
		} else if (wifidata.compare(0, 18, "GET /devices HTTP/") == 0) {

			SERVER_INFO("http: requesting devices\n");

			// vyrobim odpoved
			html_out += "<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out += "<script>setTimeout(function(){window.location.reload(1);}, 1200);</script>";
			html_out += menu;
			html_out += "<h1>Devices</h1>";

			SERVER_TRACE("http: ceka se na lock\n");
			if (DevList::lock() == DEVLIST_OK) {

				SERVER_TRACE("http: locked\n");

				uint32_t size = 0;
				int16_t short_id = 0;
				char* full_id = NULL;
				ItfEnum_TypeDef itf = ITF_UNKNOWN;
				bool saved = false;
				StateEnum_TypeDef state = DEV_STATE_UNKNOWN;
				unsigned char timeout_cnt = 0;
				long int time = 0;
				char alias[32];			// todo: dodat #define velikosti



				size = DevList::get_list_length();
				sprintf(_buffer, "<h2>Device list in Yoda (%d/%d)</h2>", (int) size, (int) DevList::get_list_capacity());
				html_out += _buffer;

				sprintf(_buffer, "<div style=\"font-family: monospace; white-space: pre;\">[##] Short / Full ID                   Interface             State              (State code)</div>");
				html_out += _buffer;
				for (int i = 0; i < size; i++) {
					// Format radku
					sprintf(_buffer, "<div style=\"font-family: monospace; white-space: pre;\">");
					html_out += _buffer;

					// Index
					sprintf(_buffer, "[%2d] ", i);
					html_out += _buffer;

					// Short ID
					if (DevList::get_short_id_at_index(&short_id, i) != DEVLIST_OK) {
						SERVER_ERROR("server: devlist read error\n");
					}
					sprintf(_buffer, "0x%03X   ", short_id);
					html_out += _buffer;

					// Full ID
					if (DevList::get_full_id_at_index(&full_id, i) != DEVLIST_OK) {
						SERVER_ERROR("server: devlist read error\n");
					}
					sprintf(_buffer, "%s  ", full_id);
					html_out += _buffer;


					// Interface
					if (DevList::get_itf_at_index(&itf, i) != DEVLIST_OK) {
						SERVER_ERROR("server: devlist read error\n");
					}
					switch (itf) {
						case ITF_UNKNOWN:
							html_out += "<span style=\"color:#FF0000;\">unknown</span>  ";
							break;
						case ITF_NRF:
							html_out += "<span style=\"color:#00D000;\">NRF905 </span>  ";
							break;
						case ITF_RS485:
							html_out += "<span style=\"color:#0000FF;\">RS485  </span>  ";
							break;
						default:
							html_out += "<span style=\"color:#FF0000;\">error  </span>  ";
					}


					// Saved
					if(DevList::is_saved_at_index(&saved, i) != DEVLIST_OK) {
						SERVER_ERROR("server: devlist read error\n");
					}
					html_out += "saved=";
					if (saved) {
						html_out += "<span style=\"color:#00D000;\">true  </span> ";
					} else {
						html_out += "<span style=\"color:#FF0000;\">false </span> ";
					}


					// State
					if(DevList::get_state_at_index(&state, i) != DEVLIST_OK) {
						SERVER_ERROR("server: devlist read error\n");
					}
					html_out += "state=";
					switch (state) {
						case DEV_STATE_UNKNOWN:
							html_out += "<span style=\"color:#FF0000;\">unknown      </span>";
							break;
						case DEV_STATE_DISCONNECTED:
							html_out += "<span style=\"color:#FF0000;\">disconnected </span>";
							break;
						case DEV_STATE_ADD:
							html_out += "<span style=\"color:#0000FF;\">add          </span>";
							break;
						case DEV_STATE_ALIVE:
							html_out += "<span style=\"color:#0000FF;\">alive        </span>";
							break;
						case DEV_STATE_ENUMERATED:
							html_out += "<span style=\"color:#00D000;\">enumerated   </span>";
							break;
						case DEV_STATE_REMOVE:
							html_out += "<span style=\"color:#0000FF;\">remove       </span>";
							break;
						case DEV_STATE_TIMEOUT:
							html_out += "<span style=\"color:#FF0000;\">timeout      </span>";
							break;
						case DEV_STATE_DEAD:
							html_out += "<span style=\"color:#FF0000;\">dead          </span>";
							break;
						case DEV_STATE_LOST:
							html_out += "<span style=\"color:#FF0000;\">lost         </span>";
							break;
						default:
							html_out += "<span style=\"color:#FF0000;\">error        </span>";
					}

					// State jeste ciselne.
					sprintf(_buffer, "(0x%02X) ", state);
					html_out += _buffer;

					// Activity_cntr
					unsigned char activity_cntr = 0;
					DevList::get_activity_cntr_at_index(&activity_cntr, i);
					sprintf(_buffer, " activity_cntr=%2d", activity_cntr);
					html_out += _buffer;


					// Timeout_cnt
					if(DevList::get_timeout_cnt(&timeout_cnt, full_id) != DEVLIST_OK) {
						SERVER_ERROR("server: devlist read error\n");
					}
					sprintf(_buffer, " timeout_cnt=%2d", timeout_cnt);
					html_out += _buffer;

					// Alias
					if (DevList::get_alias(alias, full_id) == DEVLIST_OK) {
						sprintf(_buffer, " alias=<i>%s</i>", alias);
						html_out += _buffer;
					} else {
						SERVER_ERROR("server: devlist read error\n");
					}

					// Time
					if(DevList::get_time_at_index(&time, i) != DEVLIST_OK) {
						SERVER_ERROR("server: devlist read error\n");
					}
					// mbed time is int (not unsigned int) according to mbed specification
					sprintf(_buffer, "  time=%d", (int) time);
					html_out += _buffer;


					// Format radku - konec
					sprintf(_buffer, "</div>");
					html_out += _buffer;
				}


				DevList::unlock();

				/*
				 * Sender temporarily removed from HTTP view
				 * If it will be necessary again, its better to implement it in separate item in menu
				 */
				/*
				sprintf(_buffer, "<h2>Sender status</h2>");
				html_out += _buffer;

				sprintf(_buffer, "<div style=\"font-family: monospace; white-space: pre;\">");
				html_out += _buffer;

				html_out += "<h3>Bus states</h3>";
				// Dratova sbernice
				sprintf(_buffer, "<div>");
				html_out += _buffer;
				sprintf(_buffer, "RS485  is_ready()=%s    ",  ByzanceCore::_sender->_plus_rs485->is_ready() ? "<span style=\"color:#00D000;\">true  </span>" : "<span style=\"color:#FF0000;\">false</span> ");
				html_out += _buffer;
				sprintf(_buffer, "plus_state=%d,  ", (int) ByzanceCore::_sender->_plus_rs485->getPlusState());
				html_out += _buffer;
				sprintf(_buffer, "bin_state=%d,  ", (int) ByzanceCore::_sender->_plus_rs485->getBinState());
				html_out += _buffer;
				sprintf(_buffer, "enum_state=%d,  ", (int) ByzanceCore::_sender->_plus_rs485->getEnumState());
				html_out += _buffer;
				sprintf(_buffer, "base is_ready=%s\n", ByzanceCore::_sender->_base_nrf->get_base()->is_ready() ? "<span style=\"color:#00D000;\">true  </span>" : "<span style=\"color:#FF0000;\">false</span> ");
				html_out += _buffer;
				sprintf(_buffer, "</div>");
				html_out += _buffer;

				// Bezdratova sbernice
				sprintf(_buffer, "<div>");
				html_out += _buffer;
				sprintf(_buffer, "NRF905 is_ready()=%s    ",  ByzanceCore::_sender->_plus_nrf->is_ready() ? "<span style=\"color:#00D000;\">true  </span>" : "<span style=\"color:#FF0000;\">false</span> ");
				html_out += _buffer;
				sprintf(_buffer, "plus_state=%d,  ", (int) ByzanceCore::_sender->_plus_nrf->getPlusState());
				html_out += _buffer;
				sprintf(_buffer, "bin_state=%d,  ", (int) ByzanceCore::_sender->_plus_nrf->getBinState());
				html_out += _buffer;
				sprintf(_buffer, "enum_state=%d,  ",(int) ByzanceCore::_sender->_plus_nrf->getEnumState());
				html_out += _buffer;
				sprintf(_buffer, "base is_ready=%s\n", ByzanceCore::_sender->_base_nrf->get_base()->is_ready() ?"<span style=\"color:#00D000;\">true  </span>" : "<span style=\"color:#FF0000;\">false</span> ");
				html_out += _buffer;
				sprintf(_buffer, "</div>");
				html_out += _buffer;


				html_out += "<h3>Other</h3>";
				// Vypis NRF905 adres
				sprintf(_buffer, "<div>Yoda NRF address:    Rx=0x%08X,    Tx=0x%08X</div></br>", (int) ByzanceCore::_sender->_base_nrf->get_pckt()->get_nrf_rx_address(), (int) ByzanceCore::_sender->_base_nrf->get_pckt()->get_nrf_tx_address());
				html_out += _buffer;


				// Vypis device manager
				switch(ByzanceCore::_sender->_dev_man.state){
					case DEV_MAN_POWER_UP:
						sprintf(alias, "<span style=\"color:#FFA500;\">POWER_UP</span>");	// oranzova FFA500
						break;
					case DEV_MAN_ACTIVE:
						sprintf(alias, "<span style=\"color:#00D000;\">ACTIVE</span>");	// zelená 006400
						break;
					case DEV_MAN_DISABLE:
						sprintf(alias, "<span style=\"color:#FF0000;\">DISABLE</span>");	// cervena FF0000
						break;
					default:
						sprintf(alias, "<span style=\"color:#FF0000;\">ERROR</span>");	// cervena FF0000
				}

				sprintf(_buffer, "<div>Device manager: state=%s (%d),   sub_state=%d,   sub_state_cntr=%d,   state_backup=%d</div>", alias, (int) ByzanceCore::_sender->_dev_man.state, (int) ByzanceCore::_sender->_dev_man.sub_state, (int) ByzanceCore::_sender->_dev_man.sub_state_cntr, (int) ByzanceCore::_sender->_dev_man.state_backup);
				html_out += _buffer;

				sprintf(_buffer, "</div>");
				html_out += _buffer;

				*/

			} else {
				html_out += "devlist lock error";
				SERVER_TRACE("http: lock error\n");
			}

			html_out += "</body></html>";

			_send_response(HTTP_200_OK, html_out);

			/************************************************
			 * INPUTS
			 ************************************************/
		} else if (wifidata.compare(0, 17, "GET /inputs HTTP/") == 0) {

			SERVER_INFO("http: requesting inputs\n");

			// vyrobim odpoved
			html_out += "<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out += menu;
			html_out += "<h1>Inputs</h1>";
			html_out += "<h2>Digital</h2>";

			if (ByzanceCore::_digitalInputs->size()) {
				sprintf(_buffer, "There are %d registered digital inputs:\n", ByzanceCore::_digitalInputs->size());
				html_out += _buffer;
				html_out += "<ol start=\"0\">";
				for (unsigned int i = 0; i < ByzanceCore::_digitalInputs->size(); i++) {
					sprintf(_buffer, "<li>Digital input: %s, value = %d</li>\n", (*ByzanceCore::_digitalInputs)[i].get_name(),
							(*ByzanceCore::_digitalInputs)[i].get_last_value());
					html_out += _buffer;
				}
				html_out += "</ol>";
			} else {
				html_out += "There are no registered digital inputs";
			}

			html_out += "<h2>Analog</h2>";
			if (ByzanceCore::_analogInputs->size()) {
				sprintf(_buffer, "There are %d registered analog inputs:\n", ByzanceCore::_analogInputs->size());
				html_out += _buffer;
				html_out += "<ol start=\"0\">";
				for (unsigned int i = 0; i < ByzanceCore::_analogInputs->size(); i++) {
					sprintf(_buffer, "<li>Analog input: %s, value = %f</li>\n", (*ByzanceCore::_analogInputs)[i].getName(),
							(*ByzanceCore::_analogInputs)[i].getLastValue());
					html_out += _buffer;
				}
				html_out += "</ol>";
			} else {
				html_out += "There are no registered analog inputs";
			}

			html_out += "<h2>Message</h2>";
			if (ByzanceCore::_messageInputs->size()) {
				sprintf(_buffer, "There are %d registered message inputs:\n", ByzanceCore::_messageInputs->size());
				html_out += _buffer;
				html_out += "<ol start=\"0\">";
				for (unsigned int i = 0; i < ByzanceCore::_messageInputs->size(); i++) {
					sprintf(_buffer, "<li>Message input: %s</li>\n", (*ByzanceCore::_messageInputs)[i].get_name());
					html_out += _buffer;
				}
				html_out += "</ol>";
			} else {
				html_out += "There are no registered message inputs";
			}

			html_out += "</body></html>";

			_send_response(HTTP_200_OK, html_out);

			/************************************************
			 * SETTINGS
			 ************************************************/
		} else if (wifidata.compare(0, 19, "GET /settings HTTP/") == 0) {

			SERVER_INFO("http: requesting settings\n");

			// vyrobim odpoved
			html_out += "<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out += menu;
			html_out += "<h1>Settings</h1>";

			/*
			 * normal broker
			 */
			html_out += "<fieldset>";
			html_out += "<legend>Normal broker</legend>";
			html_out += "<form action=\"/settings-normal-broker\" method=\"post\">";

			// load mqtt structure
			struct_mqtt tmp_mqtt;
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &tmp_mqtt, sizeof(struct_mqtt));

			html_out+="<input type=\"text\" name=\"normal_broker_hostname\" value=\"";
			html_out+=tmp_mqtt.hostname;
			html_out+="\"><br>";

			html_out+="<input type=\"text\" name=\"normal_broker_port\" value=\"";
			sprintf(_buffer, "%d", (unsigned int)tmp_mqtt.port);
			html_out+=_buffer;
			html_out+="\"><br>";

			html_out+="<input type=\"text\" name=\"normal_broker_username\" value=\"";
			html_out+=tmp_mqtt.username;
			html_out+="\"><br>";

			html_out+="<input type=\"text\" name=\"normal_broker_password\" value=\"";
			html_out+=tmp_mqtt.password;
			html_out+="\"><br>";

			html_out += "<br>";
			html_out += "<input type=\"submit\" value=\"Odeslat\">";
			html_out += "</form>";
			html_out += "</fieldset>";

			html_out += "<br>";

			/*
			 * backup broker
			 */
			html_out += "<fieldset>";
			html_out += "<legend>Backup broker</legend>";
			html_out += "<form action=\"/settings-backup-broker\" method=\"post\">";

			// load mqtt structure
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &tmp_mqtt, sizeof(struct_mqtt));

			html_out+="<input type=\"text\" name=\"backup_broker_hostname\" value=\"";
			html_out+=tmp_mqtt.hostname;
			html_out+=_buffer;
			html_out+="\"><br>";

			html_out+="<input type=\"text\" name=\"backup_broker_port\" value=\"";
			sprintf(_buffer, "%d", (int)tmp_mqtt.port);
			html_out+=_buffer;
			html_out+="\"><br>";

			html_out+="<input type=\"text\" name=\"backup_broker_username\" value=\"";
			html_out+=tmp_mqtt.username;
			html_out+="\"><br>";

			html_out+="<input type=\"text\" name=\"backup_broker_password\" value=\"";
			html_out+=tmp_mqtt.password;
			html_out+="\"><br>";

			html_out += "<br>";
			html_out += "<input type=\"submit\" value=\"Odeslat\">";
			html_out += "</form>";
			html_out += "</fieldset>";

			html_out += "<br>";

			/*
			 * wifi settings
			 */
			struct_wifi_credentials tmp_credentials;
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &tmp_credentials, sizeof(struct_wifi_credentials));

			html_out+="<fieldset>";
			html_out+="<legend>WIFI credentials</legend>";
			html_out+="<form action=\"/settings-wifi\" method=\"post\">";

			html_out+="<input type=\"text\" name=\"wifi_ssid\" value=\"";
			html_out+=tmp_credentials.ssid;
			html_out+="\"><br>";

			html_out+="<input type=\"text\" name=\"wifi_pass\" value=\"";
			html_out+=tmp_credentials.pass;
			html_out+="\"><br>";

			html_out += "<br>";
			html_out += "<input type=\"submit\" value=\"Odeslat\">";
			html_out += "</form>";
			html_out += "</fieldset>";

			html_out += "<br>";

			/*
			 * CONFIGURATION
			 */

			struct_config_yoda config;
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));
			html_out+="<fieldset>";
			html_out+="<legend>Configuration</legend>";
			html_out+="<form action=\"/settings-other\" method=\"post\">";
			html_out+="Bootloader report <input type=\"checkbox\" name=\"bootloader_report\" ";
			if(config.bootloader_report){
				html_out+="checked";
			}
			html_out+="><br>";
			html_out+="Autobackup <input type=\"checkbox\" name=\"autobackup\" ";
			if(config.autobackup){
				html_out+="checked";
			}
			html_out += "><br>";

			html_out += "<br>";
			html_out += "<input type=\"submit\" value=\"Odeslat\">";
			html_out += "</form>";
			html_out += "</fieldset>";

			html_out += "</body></html>";

			_send_response(HTTP_200_OK, html_out);

			/************************************************
			 * SETTINGS - normal broker
			 ************************************************/
		} else if (wifidata.compare(0, 28, "POST /settings-normal-broker HTTP/") == 0) {

			SERVER_INFO("http: handling settings-normal-broker form\n");

			// vyrobim odpoved
			html_out += "<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out += menu;
			html_out += "<p>Normal broker is set. <a href=\"/settings\">Back to settings.</a></p>";

			html_out += "</body></html>";

			_send_response(HTTP_200_OK, html_out);

			/************************************************
			 * SETTINGS - backup broker
			 ************************************************/
		} else if (wifidata.compare(0, 28, "POST /settings-backup-broker HTTP/") == 0) {

			SERVER_INFO("http: handling settings-backup-broker form\n");

			// vyrobim odpoved
			html_out += "<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out += menu;
			html_out += "<p>Backup broker is set. <a href=\"/settings\">Back to settings.</a></p>";

			html_out += "</body></html>";

			_send_response(HTTP_200_OK, html_out);

			/************************************************
			 * SETTINGS - wifi form handling
			 ************************************************/
		} else if (wifidata.compare(0, 25, "POST /settings-wifi HTTP/") == 0) {

			SERVER_INFO("http: handling settings-wifi form\n");

			// vyrobim odpoved
			html_out += "<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out += menu;
			html_out += "<p>Wifi is set. <a href=\"/settings\">Back to settings.</a></p>";

			html_out += "</body></html>";

			_send_response(HTTP_200_OK, html_out);

			/************************************************
			 * SETTINGS - other handling
			 ************************************************/
		} else if (wifidata.compare(0, 25, "POST /settings-other HTTP/") == 0) {

			SERVER_INFO("http: handling settings-other form\n");

			// vyrobim odpoved
			html_out += "<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out += menu;
			html_out += "<p>Options are set. <a href=\"/settings\">Back to settings.</a></p>";

			html_out += "</body></html>";

			_send_response(HTTP_200_OK, html_out);

		} else {

			SERVER_ERROR("http: E404\n");

			// vyrobim odpoved
			html_out += "<html><head><title>Byzance Yoda G2</title></head><body>";
			html_out += menu;
			html_out += "<h1>ERROR 404 - Not Found</h1>";
			html_out += "Neco je spatne";
			html_out += "</body></html>";

			_send_response(HTTP_404_NOT_FOUND, html_out);

		}

		//SERVER_DEBUG("http: close connection\n");
		if (YODAHttpServer::_netsource == NETSOURCE_ETHERNET) {
			_http_socket->close();
		}

		html_out.clear();

		Thread::wait(10);
	}
}

void YODAHttpServer::_send_response(HttpErrorCodes_TypeDef code, string& data) {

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
	SERVER_INFO("server: new server event\n");
}

void YODAHttpServer::_state_changed_sock(void){
	SERVER_INFO("server: new socket event\n");
}

#endif /* TARGETS DEFINED */
