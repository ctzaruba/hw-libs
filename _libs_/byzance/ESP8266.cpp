#if defined(TARGET_BYZANCE_YODAG2)

#include "ESP8266.h"


/*
 * DEFINITIONS
 */

/*
 * Threads
 */
Thread *ESP8266::_thread_communication;
Thread *ESP8266::_thread_logic;

// Seriovka pro wifinu
Serial wifi(WIFI_TX, WIFI_RX);

DigitalOut pinRst(WIFI_RST);
DigitalOut pinGP0(WIFI_GPIO0);

// prichozi znak zachyceny v interruptu Rx wifi seriovky
char 			c = 0;

Mutex incomming_mutex;
Mutex outcomming_mutex;
//Mutex writell_mutex;

/*
 * TODO: mely by to byt v budoucnu jenom staticke pointery, aby se nepocitaly do stacku
 */
string	rx_tmp;

deque<wifimsg_struct>	*ESP8266::_wifi_outcomming;
deque<wifimsg_struct>	*ESP8266::_wifi_incomming;

Timer *ESP8266::_timer_rx;
Timer *ESP8266::_timer_msg;
Timer *ESP8266::_timeout_request;

bool ESP8266::_esp_running;
bool ESP8266::_wifi_connected;

bool ESP8266::_mqtt_enabled;	// zapnul jsem mqtt zvenku
bool ESP8266::_mqtt_connected;	// skutecny stav mqtt v esp

bool ESP8266::_http_running;

bool timer_reset = 0;

char *ESP8266::_full_id;

char *ESP8266::_mqtt_hostname; // hostname co mam nastavit do ESP
volatile bool  ESP8266::_mqtt_hostname_valid; // jestli je skutecne toto hostname nastaveno
uint32_t  ESP8266::_mqtt_port; // port co mam nastavit do ESP
bool  ESP8266::_mqtt_port_valid; // jestli je skutecne tento port nastaven

char *ESP8266::_http_ip;

char *ESP8266::_mac_address;
char *ESP8266::_firmware;

uint16_t ESP8266::_msg_counter;

#define ESP_OUTCOMMING_MSG_DELAY	200

/*
 * serial RX interrupt callback
 */
/*
 * TODO: dokumentace
 */
void ESP8266::wifi_received_char() {

	/*
	 * Funkce je volana z interruptu a ctou se v ni znaky ze seriovky
	 * Pri kazdem precteni se resetuje timer.
	 * V ESP vlakne se timer kontroluje a pokud mam prijatou cast zpravy a timer vyprsi,
	 * zprava se ukonci a ulozi do bufferu.
	 */

	// prijme znak
	rx_tmp+=wifi.getc();

	timer_reset = 1;
}

/*
 * TODO: dokumentace
 */
void ESP8266::init(char* full_id, int baud){

	ESP8266::_full_id = full_id;

	ByzanceLogger::debug("esp: starting with baud = %d\n", baud);

	// vlákno zatím vždy využilo max XXXX bytů
	// dostane přiděleny XX KiB
	// todo: pořešit priority vláken
	ESP8266::_thread_communication	= new Thread(osPriorityNormal, 512);
	ESP8266::_thread_logic			= new Thread(osPriorityLow, 2048);

	ESP8266::_wifi_incomming	= new deque<wifimsg_struct>;
	ESP8266::_wifi_outcomming	= new deque<wifimsg_struct>;

	wifi.baud(baud);
	wifi.attach(&ESP8266::wifi_received_char, Serial::RxIrq);

	rx_tmp.reserve(1024);

	pinGP0 = 1;
	pinRst = 1;

	_timer_rx = new Timer();
	_timer_rx->start();

	_timer_msg = new Timer();
	_timer_msg->start();

	_timeout_request = new Timer();

	_esp_running	= 0;
	_wifi_connected	= 0;
	_mqtt_enabled	= 0;
	_mqtt_connected	= 0;
	_http_running	= 0;


	// todo: vyrobit nejaky #define na velikosti
	_mac_address	= new char[32];
	_firmware		= new char[16];

	_msg_counter = 0;

}

// 0 if ok, negative if error (stejne jako TCP socket)
int ESP8266::connect_mqtt(char* hostname, int port, int timeout){
	_mqtt_hostname	= hostname;
	_mqtt_port		= port;

	// wifi cip jeste nenabehl
	if(_esp_running == 0) {
		ByzanceLogger::debug("esp: connect_mqtt: ESP cip jeste nebezi, zadost o pripojeni k MQTT zamitnuta\n");
		return -1;
	}


	// TODO pustit si tu nejaky timer a dat tomu cas, aby to stihlo ponabihat
	if(_mqtt_connected){

		ByzanceLogger::debug("esp: connect_mqtt: MQTT bezi z DRIVEJSKA\n");
		return 0;

	} else {

		ByzanceLogger::debug("esp: connect_mqtt: neni pripojeno, pokusim se o pripojeni\n");

		Timer t;
		t.start();

		char cmd_buffer[128];

		while(!_mqtt_hostname_valid){
			ByzanceLogger::debug("esp: connect_mqtt: setting mqtt hostname=%s, timeout = %d\n", _mqtt_hostname, t.read_ms());
			sprintf(cmd_buffer, "MQTT/HOSTNAME:%s", _mqtt_hostname);
			write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
			Thread::wait(200);
			if(t.read_ms()>timeout){
				return -1;
			}
		}

		ByzanceLogger::debug("esp: connect_mqtt: hostname nastaveno na %s, timeout = %d\n", _mqtt_hostname, t.read_ms());

		while(!_mqtt_port_valid){
			ByzanceLogger::debug("esp: connect_mqtt: setting port = %u, timeout = %d\n", (unsigned int)_mqtt_port, t.read_ms());
			sprintf(cmd_buffer, "MQTT/PORT:%u", (unsigned int)_mqtt_port);
			write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
			Thread::wait(200);
			if(t.read_ms()>timeout){
				return -2;
			}
		}

		ByzanceLogger::debug("esp: connect_mqtt: port nastaven na %u, timeout = %d\n", (unsigned int)_mqtt_port, t.read_ms());

		while(!_mqtt_connected){
			ByzanceLogger::debug("esp: connect_mqtt: connecting to mqtt server, timeout = %d\n", t.read_ms());
			sprintf(cmd_buffer, "MQTT:START");
			write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
			Thread::wait(200);
			if(t.read_ms()>timeout){
				return -3;
			}
		}

		ByzanceLogger::debug("esp: connect_mqtt: pripojeno na mqtt server, timeout = %d\n", t.read_ms());

		return 0;
	}

	return -4;
}

char* ESP8266::get_mac(void){

}

char* ESP8266::get_firmware(void){

}

/*
 * TODO: dokumentace
 */
void ESP8266::run(){
	ESP8266::_thread_communication->start(&ESP8266::thread_communication);
	ESP8266::_thread_logic->start(&ESP8266::thread_logic);
}

/*
 * TODO: dokumentace
 */
void ESP8266::stop() {
	ESP8266::_thread_communication->terminate();
	ESP8266::_thread_logic->terminate();
}

/*
 * TODO: dokumentace
 */
bool ESP8266::wifi_connected() {
	return _wifi_connected;
}

/*
 * TODO: dokumentace
 */
bool ESP8266::mqtt_connected() {
	return _mqtt_connected;
}

/*
 * TODO: dokumentace
 */
bool ESP8266::http_running() {
	return _http_running;
}

/*
 * TODO: dokumentace
 */
void ESP8266::thread_logic() {

	uint32_t i;

	char cmd_buffer[128];

	while(1){

		// pokud neni wifi cip inicializovany, kazdou sekundu se mu
		// pokusi poslat dotaz na state
		if(_esp_running == 0){

			_timeout_request->start();
			ByzanceLogger::debug("esp: wifi is not ready, posilam request na stav\n");
			sprintf(cmd_buffer, "WIFI/STATE");
			write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));

			// zkusi pockat sekundu na odpoved a pak se na to vykasle
			while(_timeout_request->read_ms()<1000){
				if(_esp_running) {
					ByzanceLogger::debug("esp: wifina behem cekani na request WIFI/STATE naskocila\n");
					break;
				}
			}
			_timeout_request->reset();

		} else {

			if((_mqtt_enabled == 1) && (_mqtt_connected == 0)){
				_timeout_request->start();
				ByzanceLogger::debug("esp: mqtt is not running, posilam request na stav\n");
				sprintf(cmd_buffer, "MQTT:START");
				write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));

				// zkusi pockat sekundu na odpoved a pak se na to vykasle
				while(_timeout_request->read_ms()<1000){
					if(_mqtt_connected) {
						ByzanceLogger::debug("esp: mqtt behem cekani na request MQTT:START naskocilo\n");
						break;
					}
				}
				_timeout_request->reset();
			}
			/*else {
				ByzanceLogger::debug("esp: MQTT bezi\n");
				Thread::wait(100);
			}
			*/

			if(_http_running == 0){
				_timeout_request->start();
				ByzanceLogger::debug("esp: http is not running, posilam request na stav\n");
				sprintf(cmd_buffer, "HTTP:START");
				write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));

				// zkusi pockat sekundu na odpoved a pak se na to vykasle
				while(_timeout_request->read_ms()<1000){
					if(_http_running) {
						ByzanceLogger::debug("esp: http behem cekani na request HTTP:START naskocilo\n");
						break;
					}
				}
				_timeout_request->reset();
			}

			/*else {
				ByzanceLogger::debug("esp: HTTP bezi\n");
				Thread::wait(100);
			}
			*/

		}


		/*
		 * PROHLEDAVANI PRICHOZICH COMMANDU
		 */

		/*
		if(incomming_mutex.trylock()!=true){
			ByzanceLogger::debug("______________\n");
			continue;
		}
		*/
		if(incomming_mutex.trylock()){
			if(_wifi_incomming->size()){

				for(i=0; i<_wifi_incomming->size(); i++){

					// pokud neni prvek v listu command, skoci na dalsi prvek
					if(_wifi_incomming->at(i).socket != SOCKET_COMMAND){
						continue;
					}

					ByzanceLogger::debug("esp: vytazeno z bufferu: %s\n", _wifi_incomming->at(i).data.c_str());;

					_timeout_request->reset();

					if(_wifi_incomming->at(i).data.compare("WIFI/STATE:CONNECTED") == 0){

						ByzanceLogger::debug("esp: prijato: WIFI connected\n");
						_wifi_connected = 1;

					} else if(_wifi_incomming->at(i).data.compare("WIFI/STATE:DISCONNECTED") == 0){

						ByzanceLogger::debug("esp: prijato: WIFI disconnected\n");
						_wifi_connected = 0;
						_mqtt_connected = 0;

					} else if(_wifi_incomming->at(i).data.compare("MQTT/STATE:CONNECTED") == 0){

						ByzanceLogger::debug("esp: prijato: MQTT connected\n");
						_mqtt_connected = 1;

					} else if(_wifi_incomming->at(i).data.compare("MQTT/STATE:DISCONNECTED") == 0){

						ByzanceLogger::debug("esp: prijato: MQTT disconnected\n");
						_mqtt_connected = 0;

					} else if(_wifi_incomming->at(i).data.compare("HTTP/STATE:RUNNING") == 0){

						ByzanceLogger::debug("esp: prijato: HTTP running\n");
						_http_running = 1;

					} else if(_wifi_incomming->at(i).data.compare("HTTP/STATE:DEAD") == 0){

						ByzanceLogger::debug("esp: prijato: HTTP dead\n");
						_http_running = 0;

					} else if(_wifi_incomming->at(i).data.compare("FLASH/STATE:RUNNING") == 0){

						ByzanceLogger::debug("esp: prijato: flash start\n");
						_esp_running = 0;
						_wifi_connected = 0;
						_mqtt_connected = 0;
						_http_running = 0;
						_mqtt_hostname_valid = 0;
						_mqtt_port_valid = 0;

					} else if(_wifi_incomming->at(i).data.compare("FLASH/STATE:END") == 0){

						ByzanceLogger::debug("esp: prijato: flash end\n");
						_esp_running = 0;
						_wifi_connected = 0;
						_mqtt_connected = 0;
						_http_running = 0;
						_mqtt_hostname_valid = 0;
						_mqtt_port_valid = 0;

					} else if(_wifi_incomming->at(i).data.substr(0,14).compare("WIFI/INFO/MAC:") == 0){

						ByzanceLogger::debug("esp: prijato: MAC adresa = %s\n", _wifi_incomming->at(i).data.substr(14).c_str());

					} else if(_wifi_incomming->at(i).data.substr(0,19).compare("WIFI/INFO/FIRMWARE:") == 0){

						ByzanceLogger::debug("esp: prijato: firmware = %s\n", _wifi_incomming->at(i).data.substr(19).c_str());

					} else if(_wifi_incomming->at(i).data.substr(0,18).compare("WIFI/STATE:RUNNING") == 0){

						ByzanceLogger::debug("esp: prijato: wifi is running!!!\n");
						_esp_running = 1;
						_timeout_request->reset();

						/*
						ByzanceLogger::debug("esp: setting fullid\n");
						sprintf(cmd_buffer, "WIFI/INFO/FULLID:%s", ESP8266::_full_id);
						write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
						*/

						/*
						ByzanceLogger::debug("esp: requesting info\n");
						sprintf(cmd_buffer, "WIFI/INFO");
						write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
						*/

						/*
						ByzanceLogger::debug("esp: starting http\n");
						sprintf(cmd_buffer, "HTTP:START");
						write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
						*/

					} else if(_wifi_incomming->at(i).data.substr(0,16).compare("WIFI/INFO/ESPID:") == 0){

						ByzanceLogger::debug("esp: prijato: ESP ID = %s\n",  _wifi_incomming->at(i).data.substr(16).c_str());

					} else if(_wifi_incomming->at(i).data.substr(0,18).compare("WIFI/INFO/FLASHID:") == 0){

						ByzanceLogger::debug("esp: prijato: FLASH ID = %s\n",  _wifi_incomming->at(i).data.substr(18).c_str());

					} else if(_wifi_incomming->at(i).data.substr(0,20).compare("WIFI/INFO/FLASHSIZE:") == 0){

						ByzanceLogger::debug("esp: prijato: FLASH SIZE = %s\n",  _wifi_incomming->at(i).data.substr(20).c_str());

					} else if(_wifi_incomming->at(i).data.substr(0,21).compare("WIFI/INFO/FLASHSPEED:") == 0){

						ByzanceLogger::debug("esp: prijato: flash speed = %s\n", _wifi_incomming->at(i).data.substr(21).c_str());

					} else if(_wifi_incomming->at(i).data.substr(0,17).compare("WIFI/INFO/FULLID:") == 0){

						ByzanceLogger::debug("esp: prijato: FULL_ID = %s\n", _wifi_incomming->at(i).data.substr(17).c_str());

					} else if(_wifi_incomming->at(i).data.substr(0,14).compare("MQTT/HOSTNAME:") == 0){

						ByzanceLogger::debug("esp: prijato: hostname = %s\n", _wifi_incomming->at(i).data.substr(14).c_str());

						if(strcmp(_mqtt_hostname, _wifi_incomming->at(i).data.substr(14).c_str()) == 0){
							ByzanceLogger::debug("esp: HOSTNAME V ESP NASTAVENO\n");
							_mqtt_hostname_valid = 1;
						} else {
							ByzanceLogger::debug("esp: HOSTNAME V ESP NEVALIDNI\n");
							_mqtt_hostname_valid = 0;
						}

					} else if(_wifi_incomming->at(i).data.substr(0,10).compare("MQTT/PORT:") == 0){

						uint32_t port = 0;
						port = atoi(_wifi_incomming->at(i).data.substr(10).c_str());

						ByzanceLogger::debug("esp: prijato: port = %d\n", port);

						if(port == ESP8266::_mqtt_port){
							ByzanceLogger::debug("esp: PORT V ESP NASTAVEN\n");
							_mqtt_port_valid = 1;
						} else {
							ByzanceLogger::debug("esp: PORT V ESP NEVALIDNI\n");
							_mqtt_port_valid = 0;
						}

					} else {

						ByzanceLogger::error("!!!!!!!! esp: prijato: unknown command = %s, len = %d!!!!!!!!!\n", _wifi_incomming->at(i).data.c_str(), _wifi_incomming->at(i).data.size());

					}

					_wifi_incomming->erase(_wifi_incomming->begin() + i);
				}
			}
			incomming_mutex.unlock();
		}

        Thread::wait(10);

	}
}

/*
 * TODO: dokumentace
 */
void ESP8266::thread_communication() {

	while(1){

		// existoval problém s tím, že se timer resetoval v interruptu při každém příchozím znaku
		// bohužel, kvůli tomu občas chcípal příjem některých znaků v interruptu
		// a znaky se ztrácely
		if(timer_reset){
			// resetuje timer
			_timer_rx->reset();
			timer_reset = 0;
		}

		/*
		 * ODCHOZI ZPRAVA DO WIFINY
		 */

	    outcomming_mutex.trylock();
		if(_wifi_outcomming->size()){

			#if DEBUG_ESP8266
			ByzanceLogger::debug("esp: > odchozi data do ESP, delka = %d, socket=%c\n", _wifi_outcomming->front().data.size(), _wifi_outcomming->front().socket);
			//ByzanceLogger::debug("data (odchozi): %s\n", message.data.c_str());
			#endif

			// low level zapise do wifiny prvni prvek z listu
			write_ll(_wifi_outcomming->front().socket, (char*)_wifi_outcomming->front().data.data(), _wifi_outcomming->front().data.size());

			// vymaze zacatek listu
			_wifi_outcomming->pop_front();

		}
		outcomming_mutex.unlock();

		// par ms uz neprisly zadne data a zaroven jich mam par nabufferovanych
		if((_timer_rx->read_ms()>10) && (rx_tmp.size())){

			#if DEBUG_ESP8266
			ByzanceLogger::debug("esp: > prichozi data z ESP, delka = %d, ", rx_tmp.size()-2);

			switch(rx_tmp.at(0)){
			  case 'C':
				  ByzanceLogger::debug("typ COMMAND\n");
				  break;
			  case 'H':
				  ByzanceLogger::debug("socket HTML\n");
				  break;
			  case 'M':
				  ByzanceLogger::debug("socket MQTT\n");
				  break;
			  default:
				  ByzanceLogger::debug(" ZAHOZENO (neznamy socket)\n");
			}
			#endif

			// zahazuje kratke zpravy
			if(rx_tmp.size()<=8) {
				//ByzanceLogger::debug("ESP: zahozena kratka prichozi zprava (len=%d)", rx_tmp.size());
				rx_tmp.clear();
				_timer_rx->reset();
				break;
			}

			/*
			 * ULOZENI DO BUFFERU
			 */

			if((rx_tmp.at(0)=='M') || (rx_tmp.at(0)=='H') || (rx_tmp.at(0)=='C')){

				//TODO: tu by se melo prepocitat prichozi CRC

				uint32_t i = 0;

				//
				uint16_t crc_expected = 0;
				uint16_t crc_received = 0;

				//ByzanceLogger::debug("esp: rx_tmp(1) = 0x%02X, rx_tmp(2) = 0x%02X\n", rx_tmp.at(2), rx_tmp.at(3));

				crc_expected  = rx_tmp.at(2)<<8;
				crc_expected |= rx_tmp.at(3);

				wifimsg_struct message;
				// usekne prvni 2 znaky a ulozi
				message.data.assign(rx_tmp.substr(8));
				message.socket = (socket_t)rx_tmp.at(0);
				//ByzanceLogger::debug("data (prichozi): %s\n", message.data.c_str());

				for(i=0; i<message.data.size(); i++){
					crc_received ^= message.data.at(i);
				}

				uint16_t len_expected;
				uint16_t counter_received;

				len_expected  = rx_tmp.at(4)<<8;
				len_expected |= rx_tmp.at(5);

				counter_received  = rx_tmp.at(6)<<8;
				counter_received |= rx_tmp.at(7);

				message.data.size();

				//ByzanceLogger::debug("esp: prichozi data; len_expected = %d, len_received = %d, counter_received = %d\n", len_expected, message.data.size(), counter_received);

				//ByzanceLogger::debug("esp: prisly data; crc_received = 0x%04X, crc_expected = 0x%04X\n", crc_received, crc_expected);

				if(crc_received!=crc_expected) {
					ByzanceLogger::debug("esp: >>>>>>>>>>>>>>>>>> prichozi data zahozena kvuli CRC\n", crc_received, crc_expected);
				} else {
					//ByzanceLogger::debug("esp: budeme pridavat\n");

					incomming_mutex.lock();
					_wifi_incomming->push_back(message);
					incomming_mutex.unlock();
				}
			}

			rx_tmp.clear();
			_timer_rx->reset();
		}

		Thread::wait(1);
	}
}

bool ESP8266::readable(){

	if(incomming_mutex.trylock()){
		if(_wifi_incomming->size()){
			incomming_mutex.unlock();
			return 1;
		} else {
			incomming_mutex.unlock();
			return 0;
		}
	}

	return 0;
}

bool ESP8266::readable(socket_t socket){

	if(incomming_mutex.trylock()){
		uint32_t i;

		// pokud neco v bufferu je
		if(_wifi_incomming->size()){

			// jdu polozku po polozce a divam se, jestli patri do konrektniho socketu
			for(i=0; i<_wifi_incomming->size(); i++){
				if(_wifi_incomming->at(i).socket == socket){
					// pokud je alespon jedna zprava pro dany socket, vratim true
					incomming_mutex.unlock();
					return 1;
				}
			}
		}

		incomming_mutex.unlock();
	}

	return 0;

}

int ESP8266::pending(){

	return _wifi_incomming->size();
}

int ESP8266::pending(socket_t socket){

	uint32_t tmp = 0;

	if(incomming_mutex.trylock()){
		uint32_t i;

		// pokud neco v bufferu je
		if(_wifi_incomming->size()){

			// jdu polozku po polozce a divam se, jestli patri do konrektniho socketu
			for(i=0; i<_wifi_incomming->size(); i++){
				if(_wifi_incomming->at(i).socket == socket){
					tmp++;
				}
			}
		}

		incomming_mutex.unlock();
	}

	// vratim pocet zprav, ktere patri danemu socketu
	return tmp;

}

/*
 * TODO: dokumentace
 */
//  Number of received bytes on success, negative error code on failure
int ESP8266::read(socket_t socket, string& data){

	if(_esp_running == 0){
		//ByzanceLogger::debug("ESP: cip jeste nebezi, odmitam jakekoliv cteni\n");
		return 0;
	}

	if((socket==SOCKET_MQTT) && (_mqtt_connected==0)){
		//ByzanceLogger::debug("ESP: mqtt jeste neni ready, odmitam MQTT cteni\n");
		return 0;
	}

	if((socket==SOCKET_HTTP) && (_http_running==0)){
		//ByzanceLogger::debug("ESP: http jeste neni ready, odmitam HTTP cteni\n");
		return 0;
	}

	if(incomming_mutex.trylock()){

		uint32_t i = 0;
		wifimsg_struct message;

		if(_wifi_incomming->size()){

			for(i=0; i<_wifi_incomming->size(); i++){

				// prectu prvni polozku z wifi bufferu
				message = _wifi_incomming->at(i);

				if(message.socket == socket){
					data.assign(message.data);

					// smazu prvni polozku
					_wifi_incomming->pop_front();
					incomming_mutex.unlock();
					return data.size();
				}
			}
		}

		incomming_mutex.unlock();
	}

	// prichozi buffer je prazdny
	return 0;
}

//  Number of received bytes on success, negative error code on failure
int ESP8266::read(socket_t socket, char* buffer, int len){

	if(_esp_running == 0){
		//ByzanceLogger::debug("ESP: cip jeste nebezi, odmitam jakekoliv cteni\n");
		return 0;
	}

	if((socket==SOCKET_MQTT) && (_mqtt_connected==0)){
		//ByzanceLogger::debug("ESP: mqtt jeste neni ready, odmitam MQTT cteni\n");
		return 0;
	}

	if((socket==SOCKET_HTTP) && (_http_running==0)){
		//ByzanceLogger::debug("ESP: http jeste neni ready, odmitam HTTP cteni\n");
		return 0;
	}

	if(incomming_mutex.trylock()){

		uint32_t i = 0;

		if(_wifi_incomming->size()){

			for(i=0; i<_wifi_incomming->size(); i++){

				if(_wifi_incomming->at(i).socket == socket){

					int skutecnadelka;

					skutecnadelka = _wifi_incomming->at(i).data.copy((char*)buffer, len, 0);
					buffer[skutecnadelka] = 0x00;

					string zbyvajici_znaky;

					// smazu prvnich n-znaku
					zbyvajici_znaky.assign(_wifi_incomming->at(i).data.erase(0, len));

					if(zbyvajici_znaky.size()){
						_wifi_incomming->at(i).data.assign(zbyvajici_znaky);

					} else {
						// smazu i-tý prvek z deque
						_wifi_incomming->erase(_wifi_incomming->begin() + i);
					}

					// vratim skutecnou platnou delku dat, co jsem cetl
					incomming_mutex.unlock();
					return skutecnadelka;

				}
			}
		}

		incomming_mutex.unlock();
	}

	return 0;
}


/*
 * TODO: dokumentace
 * TODO: návratová hodnota
 */
// Number of sent bytes on success, negative error code on failure
int ESP8266::write(socket_t socket, string data){

	if(_esp_running == 0){
		//ByzanceLogger::debug("ESP: cip jeste nebezi, odmitam jakykoliv zapis\n");
		return 0;
	}

	if((socket==SOCKET_MQTT) && (_mqtt_connected==0)){
		//ByzanceLogger::debug("ESP: mqtt jeste neni ready, odmitam MQTT zapis\n");
		return 0;
	}

	if((socket==SOCKET_HTTP) && (_http_running==0)){
		//ByzanceLogger::debug("ESP: http jeste neni ready, odmitam HTTP zapis\n");
		return 0;
	}

	if(outcomming_mutex.trylock()){

		#if DEBUG_ESP8266
		ByzanceLogger::debug("esp: posilam do wifiny %d znaku\n", data.size());
		#endif

		wifimsg_struct message;
		message.data.assign(data);
		message.socket = socket;

		_wifi_outcomming->push_back(message);

		outcomming_mutex.unlock();

		return data.size();

	}

	return 0;

}

/*
 * TODO: dokumentace
 * TODO: návratová hodnota
 */
// Number of sent bytes on success, negative error code on failure
int ESP8266::write(socket_t socket, const char* buffer, int len){

	if(_esp_running == 0){
		//ByzanceLogger::debug("ESP: cip jeste nebezi, odmitam jakykoliv zapis\n");
		return 0;
	}

	if((socket==SOCKET_MQTT) && (_mqtt_connected==0)){
		//ByzanceLogger::debug("ESP: mqtt jeste neni ready, odmitam MQTT zapis\n");
		return 0;
	}

	if((socket==SOCKET_HTTP) && (_http_running==0)){
		//ByzanceLogger::debug("ESP: http jeste neni ready, odmitam HTTP zapis\n");
		return 0;
	}


	if(outcomming_mutex.trylock()){

		#if DEBGUG_ESP8266
		ByzanceLogger::debug("esp: posilam do wifiny %d znaku\n", len);
		#endif

		// TODO: nesel by tu vytvorit jenom pointer na message,
		// ktery by se predal outcomming bufferu?
		wifimsg_struct message;
		message.data.assign((const char *)buffer, (size_t)len);
		message.socket = socket;

		_wifi_outcomming->push_back(message);
		outcomming_mutex.unlock();

		return len;
	}

	return 0;
}

/*
 * TODO: dokumentace
 * TODO: návratová hodnota
 */
int ESP8266::write_ll(socket_t socket, char* buffer, uint32_t len){

	//writell_mutex.lock();
	//ByzanceLogger::debug("ESP: snazim se odeslat len = %d\n", len);
	//ByzanceLogger::debug("ESP: snazim se odeslat toto %s, len = %d\n", buffer, len);

	// pokud od odeslani posledni zpravy uplynulo mene nez
	if(_timer_msg->read_ms()<ESP_OUTCOMMING_MSG_DELAY){
		//ByzanceLogger::debug("ESP: odeslani: cekam jeste %d ms\n", ESP_OUTCOMMING_MSG_DELAY-_timer_msg->read_ms());
		Thread::wait(ESP_OUTCOMMING_MSG_DELAY-_timer_msg->read_ms());
	} else {
		//ByzanceLogger::debug("ESP: odeslani: necekam\n");
	}

	//ByzanceLogger::debug("ESP: odesilani proslo pres timer\n");

	uint32_t i = 0;

	/*
	 * STRUKTURA PACKETU
	 * BYTE0 - SOCKET
	 * BYTE1 - FUTURE USE
	 * BYTE2 - CRC MSB
	 * BYTE3 - CRC LSB
	 * BYTE4 - SIZE MSB
	 * BYTE5 - SIZE LSB
	 * BYTE6 - MSGCNT MSB
	 * BYTE7 - MSGCNT LSB
	 */

	// posle do wifiny typ socketu
	wifi.putc(socket);
	// future
	wifi.putc(0x00);

	uint16_t crc = 0;

	for(i=0; i<len; i++){
		crc^=buffer[i];
	}

	//ByzanceLogger::debug("esp: odesilane CRC bude = 0x%04X\n", crc);

	// CRC MSB
	wifi.putc((uint8_t)(crc>>8)&0xFF);
	// CRC LSB
	wifi.putc((uint8_t)(crc&0xFF));

	// LEN MSB
	wifi.putc((uint8_t)(len>>8)&0xFF);
	// LEN LSB
	wifi.putc((uint8_t)(len&0xFF));

	// MSGCNT MSB
	wifi.putc((uint8_t)(_msg_counter>>8)&0xFF);
	// MSGCNT LSB
	wifi.putc((uint8_t)(_msg_counter&0xFF));

	// posle do wifiny data
	for(i=0; i<len; i++){
		wifi.putc(buffer[i]);
	}

	// vyresetuje odesilaci timer
	_timer_msg->reset();

	_msg_counter++;

	//ByzanceLogger::debug("ESP: odeslani: probehlo\n");
	//writell_mutex.unlock();

	return len;
}

/*
 * TODO: dokumentace
 * TODO: návratová hodnota
 */
char ESP8266::command_read(char* buffer, uint32_t len, uint32_t timeout){

	// TODO: dodelat rozhrani prikazu na ESP

	return 0;
}

/*
 * TODO: dokumentace
 */
uint32_t ESP8266::get_stack_size_communication(void) {
	return _thread_communication->stack_size();
}

/*
 * TODO: dokumentace
 */
uint32_t ESP8266::get_free_stack_communication(void) {
	return _thread_communication->free_stack();
}

/*
 * TODO: dokumentace
 */
uint32_t ESP8266::get_used_stack_communication(void) {
	return _thread_communication->used_stack();
}

/*
 * TODO: dokumentace
 */
uint32_t ESP8266::get_max_stack_communication(void) {
	return _thread_communication->max_stack();
}

/*
 * TODO: dokumentace
 */
uint32_t ESP8266::get_stack_size_logic(void) {
	return _thread_logic->stack_size();
}

/*
 * TODO: dokumentace
 */
uint32_t ESP8266::get_free_stack_logic(void) {
	return _thread_logic->free_stack();
}

/*
 * TODO: dokumentace
 */
uint32_t ESP8266::get_used_stack_logic(void) {
	return _thread_logic->used_stack();
}

/*
 * TODO: dokumentace
 */
uint32_t ESP8266::get_max_stack_logic(void) {
	return _thread_logic->max_stack();
}

#endif
