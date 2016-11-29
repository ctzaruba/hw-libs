#if defined(TARGET_BYZANCE_YODAG2)

#include "ESP8266.h"

/*
 * Threads
 */
Thread *ESP8266::_thread_communication;

// Seriovka pro wifinu
Serial wifi(WIFI_TX, WIFI_RX);

DigitalOut pinRst(WIFI_RST);
DigitalOut pinGP0(WIFI_GPIO0);

// prichozi znak zachyceny v interruptu Rx wifi seriovky
char 			c = 0;

/*
 * TODO: mely by to byt v budoucnu jenom staticke pointery, aby se nepocitaly do stacku
 */
string	prichozi_data;

deque<wifimsg_struct>	*ESP8266::_wifi_outcomming;
deque<wifimsg_struct>	*ESP8266::_wifi_incomming;

Timer *ESP8266::_timer_rx;
Timer *ESP8266::_timer_msg;

bool ESP8266::_wifi_running;
bool ESP8266::_wifi_connected;
bool ESP8266::_mqtt_connected;
bool ESP8266::_http_running;

bool timer_reset = 0;

char *ESP8266::_full_id;

char *ESP8266::_mqtt_hostname;
int	  ESP8266::_mqtt_port;

char *ESP8266::_http_ip;

char *ESP8266::_mac_address;
char *ESP8266::_firmware;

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
	prichozi_data+=wifi.getc();;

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
	ESP8266::_thread_communication	= new Thread(osPriorityLow, 2048);

	ESP8266::_wifi_incomming	= new deque<wifimsg_struct>;
	ESP8266::_wifi_outcomming	= new deque<wifimsg_struct>;

	wifi.baud(baud);
	wifi.attach(&ESP8266::wifi_received_char, Serial::RxIrq);

	prichozi_data.reserve(1024);

	pinGP0 = 1;
	pinRst = 1;

	_timer_rx = new Timer();
	_timer_rx->start();

	_timer_msg = new Timer();
	_timer_msg->start();

	_wifi_running	= 0;
	_wifi_connected	= 0;
	_mqtt_connected	= 0;
	_http_running	= 0;

	// todo: vyrobit nejaky #define na velikosti
	_mac_address	= new char[32];
	_firmware		= new char[16];

}

void ESP8266::mqtt_connection(char* hostname, int port){
	_mqtt_hostname	= hostname;
	_mqtt_port		= port;

	// TODO: zrovna by se to mohlo při zavolání této funkce nahrát do ESP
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
}

/*
 * TODO: dokumentace
 */
void ESP8266::stop() {
	ESP8266::_thread_communication->terminate();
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
void ESP8266::thread_communication() {

	uint32_t i;

	char cmd_buffer[128];

	while(1){

		// pokud neni wifi cip inicializovany, kazdou sekundu se mu
		// pokusi poslat dotaz na state
		if(_wifi_running == 0){

			if(_timer_msg->read_ms()>500){

				ByzanceLogger::debug("esp: wifi is not ready!!!\n");

				sprintf(cmd_buffer, "STATE");
				write(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
				_timer_msg->reset();
			}
		}

		// existoval problém s tím, že se timer resetoval v interruptu při každém příchozím znaku
		// bohužel, kvůli tomu občas chcípal příjem některých znaků v interruptu
		// a znaky se ztrácely
		if(timer_reset){
			// resetuje timer
			_timer_rx->reset();
			timer_reset = 0;
		}

		// par ms uz neprisly zadne data a zaroven jich mam par nabufferovanych
		if((_timer_rx->read_ms()>10) && (prichozi_data.size())){
			#if DEBUG_ESP8266
			ByzanceLogger::debug("esp: !!! prichozi data z ESP, delka = %d, ", prichozi_data.size()-2);

		    switch(prichozi_data.at(0)){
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
		    	  ByzanceLogger::debug(" ZAHOZENO\n");
		    }
			#endif

		    // zahazuje kratke zpravy
		    if(prichozi_data.size()<=2) {
				prichozi_data.clear();
				_timer_rx->reset();
				break;
		    }

		    /*
		     * ULOZENI DO BUFFERU
		     */
		    if((prichozi_data.at(0)=='M') || (prichozi_data.at(0)=='H') || (prichozi_data.at(0)=='C')){
		    	wifimsg_struct message;
		    	message.crc = 0;
		    	// usekne prvni 2 znaky a ulozi
		    	message.data.assign(prichozi_data.substr(2));
		    	message.socket = (socket_t)prichozi_data.at(0);
		    	//ByzanceLogger::debug("data (prichozi): %s\n", message.data.c_str());

		    	_wifi_incomming->push_back(message);
		    }

			prichozi_data.clear();
			_timer_rx->reset();
		}

		/*
		 * ODCHOZI ZPRAVA DO WIFINY
		 */
		if(_wifi_outcomming->size()){

			#if DEBUG_ESP8266
			ByzanceLogger::debug("esp: !!! odchozi data do ESP, delka = %d, socket=%c, crc=%d\n", message.data.size(), message.socket, message.crc);
			//ByzanceLogger::debug("data (odchozi): %s\n", message.data.c_str());
			#endif

			// posle do wifiny typ socketu
			wifi.putc(_wifi_outcomming->front().socket);
			// posle do wifiny crc
			wifi.putc(_wifi_outcomming->front().crc);

			// posle do wifiny data
			for(i=0; i<_wifi_outcomming->front().data.size(); i++){
				wifi.putc(_wifi_outcomming->front().data.at(i));
			}

			// vymaze zacatek listu
			_wifi_outcomming->pop_front();

			// musi byt vetsi nez CHARACTER_TIME_DIFF ve WIFI cipu
			Thread::wait(20);
			//wait_ms(100);
		}

		/*
		 * PROHLEDAVANI PRICHOZICH COMMANDU
		 */
		if(_wifi_incomming->size()){

			for(i=0; i<_wifi_incomming->size(); i++){

				// pokud neni prvek v listu command, skoci na dalsi prvek
				if(_wifi_incomming->at(i).socket != SOCKET_COMMAND){
					continue;
				}

				if(_wifi_incomming->at(i).data.compare("WIFI:CONNECTED") == 0){

					ByzanceLogger::debug("esp: WIFI connected\n");
					_wifi_connected = 1;

				} else if(_wifi_incomming->at(i).data.compare("WIFI:DISCONNECTED") == 0){

					ByzanceLogger::debug("esp: WIFI disconnected\n");
					_wifi_connected = 0;

				} else if(_wifi_incomming->at(i).data.compare("MQTT:CONNECTED") == 0){

					ByzanceLogger::debug("esp: MQTT connected\n");
					_mqtt_connected = 1;

				} else if(_wifi_incomming->at(i).data.compare("MQTT:DISCONNECTED") == 0){

					ByzanceLogger::debug("esp: MQTT disconnected\n");
					_mqtt_connected = 0;

				} else if(_wifi_incomming->at(i).data.compare("FLASH:START") == 0){

					ByzanceLogger::debug("esp: flash start\n");
					_wifi_running = 0;

				} else if(_wifi_incomming->at(i).data.compare("FLASH:END") == 0){

					ByzanceLogger::debug("esp: flash end\n");
					_wifi_running = 0;

				} else if(_wifi_incomming->at(i).data.substr(0,4).compare("MAC:") == 0){

					ByzanceLogger::debug("esp: MAC adresa = %s\n", _wifi_incomming->at(i).data.substr(4).c_str());

				} else if(_wifi_incomming->at(i).data.substr(0,5).compare("FIRM:") == 0){

					ByzanceLogger::debug("esp: firmware = %s\n", _wifi_incomming->at(i).data.substr(5).c_str());

				} else if(_wifi_incomming->at(i).data.substr(0,7).compare("RUNNING") == 0){

					ByzanceLogger::debug("esp: wifi is running!!!\n");
					_wifi_running = 1;

					sprintf(cmd_buffer, "INFO");
					write(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));

				} else if(_wifi_incomming->at(i).data.substr(0,6).compare("ESPID:") == 0){

					ByzanceLogger::debug("esp: ESP ID = %s\n",  _wifi_incomming->at(i).data.substr(6).c_str());

				} else if(_wifi_incomming->at(i).data.substr(0,8).compare("FLASHID:") == 0){

					ByzanceLogger::debug("esp: FLASH ID = %s\n",  _wifi_incomming->at(i).data.substr(8).c_str());

				} else if(_wifi_incomming->at(i).data.substr(0,10).compare("FLASHSIZE:") == 0){

					ByzanceLogger::debug("esp: FLASH SIZE = %s\n",  _wifi_incomming->at(i).data.substr(10).c_str());

				} else if(_wifi_incomming->at(i).data.substr(0,11).compare("FLASHSPEED:") == 0){

					ByzanceLogger::debug("esp: flash speed = %s\n", _wifi_incomming->at(i).data.substr(11).c_str());

				} else if(_wifi_incomming->at(i).data.substr(0,7).compare("FULLID:") == 0){

					ByzanceLogger::debug("esp: FULL_ID = %s\n", _wifi_incomming->at(i).data.substr(7).c_str());

				} else if(_wifi_incomming->at(i).data.substr(0,9).compare("HOSTNAME:") == 0){

					ByzanceLogger::debug("esp: hostname = %s\n", _wifi_incomming->at(i).data.substr(9).c_str());

				} else if(_wifi_incomming->at(i).data.substr(0,5).compare("PORT:") == 0){

					ByzanceLogger::debug("esp: port = %s\n", _wifi_incomming->at(i).data.substr(5).c_str());

				} else {

					ByzanceLogger::error("esp: unknown command!!!\n");

				}

				_wifi_incomming->erase(_wifi_incomming->begin() + i);
			}
		}


        Thread::wait(1);

	}
}

bool ESP8266::readable(){

	if(_wifi_incomming->size()){
		return 1;
	} else {
		return 0;
	}
}

bool ESP8266::readable(socket_t socket){

	uint32_t i;

	// pokud neco v bufferu je
	if(_wifi_incomming->size()){

		// jdu polozku po polozce a divam se, jestli patri do konrektniho socketu
		for(i=0; i<_wifi_incomming->size(); i++){
			if(_wifi_incomming->at(i).socket == socket){
				// pokud je alespon jedna zprava pro dany socket, vratim true
				return 1;
			}
		}
	}

	return 0;

}

int ESP8266::pending(){

	return _wifi_incomming->size();
}

int ESP8266::pending(socket_t socket){

	uint32_t i;
	uint32_t tmp = 0;

	// pokud neco v bufferu je
	if(_wifi_incomming->size()){

		// jdu polozku po polozce a divam se, jestli patri do konrektniho socketu
		for(i=0; i<_wifi_incomming->size(); i++){
			if(_wifi_incomming->at(i).socket == socket){
				tmp++;
			}
		}
	}

	// vratim pocet zprav, ktere patri danemu socketu
	return tmp;

}

/*
 * TODO: dokumentace
 */
//  Number of received bytes on success, negative error code on failure
int ESP8266::read(socket_t socket, string& data){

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
				return data.size();
			}
		}
	}

	// prichozi buffer je prazdny
	return -1;
}

//  Number of received bytes on success, negative error code on failure
int ESP8266::read(socket_t socket, char* buffer, int len){

	uint32_t i = 0;

	if(_wifi_incomming->size()){

		for(i=0; i<_wifi_incomming->size(); i++){

			if(_wifi_incomming->at(i).socket == socket){

				int skutecnadelka;

				skutecnadelka = _wifi_incomming->at(i).data.copy((char*)buffer, len, 0);
				buffer[skutecnadelka] = 0x00;
				#if DEBUG_ESP8266
				ByzanceLogger::debug("buffer=%s, size=%d\n", buffer, skutecnadelka);
				#endif

				string zbyvajici_znaky;

				// smazu prvnich n-znaku
				zbyvajici_znaky.assign(_wifi_incomming->at(i).data.erase(0, len));
				#if DEBUG_ESP8266
				ByzanceLogger::debug("v stringu zbylo toto:%s\n", (char*)zbyvajici_znaky.data());
				#endif

				if(zbyvajici_znaky.size()){
					_wifi_incomming->at(i).data.assign(zbyvajici_znaky);
					#if DEBUG_ESP8266
					ByzanceLogger::debug("neco zbylo\n");
					#endif
					_wifi_incomming->at(i).data.assign(zbyvajici_znaky);
				} else {
					#if DEBUG_ESP8266
					ByzanceLogger::debug("nic nezbylo, mazu\n");
					#endif
					// smazu i-tý prvek z deque
					_wifi_incomming->erase(_wifi_incomming->begin() + i);
				}

				// vratim skutecnou platnou delku dat, co jsem cetl
				return skutecnadelka;

			}
		}
	}

	return -1;
}


/*
 * TODO: byla by pekna pretizena funkce read a write, ktera by mela parametry char* buffer a size_t len
 */

/*
 * TODO: dokumentace
 * TODO: návratová hodnota
 */
// Number of sent bytes on success, negative error code on failure
int ESP8266::write(socket_t socket, string data){

	#if DEBUG_ESP8266
	ByzanceLogger::debug("esp: posilam do wifiny %d znaku\n", data.size());
	#endif

	wifimsg_struct message;
	message.crc = 0;
	message.data.assign(data);
	message.socket = socket;

	_wifi_outcomming->push_back(message);

	#if DEBUG_ESP8266
	ByzanceLogger::debug("esp: pushlo se to\n", data.size());
	#endif

	return data.size();
}

int ESP8266::write(socket_t socket, const char* buffer, int len){

	#if DEBGUG_ESP8266
	ByzanceLogger::debug("esp: posilam do wifiny %d znaku\n", len);
	#endif

	wifimsg_struct message;
	message.crc = 0;
	message.data.assign((const char *)buffer, (size_t)len);
	message.socket = socket;

	_wifi_outcomming->push_back(message);

	return len;
}

/*
 * TODO: dokumentace
 * TODO: návratová hodnota
 */
char ESP8266::command(char* buffer, uint32_t len){

	// TODO: dodelat rozhrani prikazu na ESP

	return 0;
}

/*
 * TODO: dokumentace
 */
uint32_t ESP8266::get_stack_size(void) {
	return _thread_communication->stack_size();
}

/*
 * TODO: dokumentace
 */
uint32_t ESP8266::get_free_stack(void) {
	return _thread_communication->free_stack();
}

/*
 * TODO: dokumentace
 */
uint32_t ESP8266::get_used_stack(void) {
	return _thread_communication->used_stack();
}

/*
 * TODO: dokumentace
 */
uint32_t ESP8266::get_max_stack(void) {
	return _thread_communication->max_stack();
}

#endif
