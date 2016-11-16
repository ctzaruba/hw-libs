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
//list<string>	prichozi_buffer;
//char posledni[4];

list<wifimsg_struct>	*ESP8266::_wifi_outcomming;
list<wifimsg_struct>	*ESP8266::_wifi_incomming;

//Timer t;
Timer *ESP8266::_timer;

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

	// resetuje timer
	_timer->reset();
}

/*
 * TODO: dokumentace
 */
void ESP8266::init(int baud){
	// vlákno zatím vždy využilo max XXXX bytů
	// dostane přiděleny XX KiB
	// todo: pořešit priority vláken
	ESP8266::_thread_communication	= new Thread(osPriorityLow, 2048);

	ESP8266::_wifi_incomming	= new list<wifimsg_struct>;
	ESP8266::_wifi_outcomming	= new list<wifimsg_struct>;

	wifi.baud(115200);
	wifi.attach(&ESP8266::wifi_received_char, Serial::RxIrq);

	prichozi_data.reserve(1024);

	pinGP0 = 1;
	pinRst = 1;

	_timer = new Timer();
	_timer->start();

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
void ESP8266::thread_communication() {

	uint32_t i;

	while(1){

		// par ms uz neprisly zadne data a zaroven jich mam par nabufferovanych
		if((_timer->read_ms()>100) && (prichozi_data.size())){
			ByzanceLogger::debug("esp: !!! prichozi data z ESP, delka=%d, ", prichozi_data.size()-2);

			/*
			 * JENOM PRO ZOBRAZENI
			 */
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

		    /*
		     * ULOZENI DO BUFFERU
		     */
		    if((prichozi_data.at(0)=='M') || (prichozi_data.at(0)=='H') || (prichozi_data.at(0)=='C')){
		    	wifimsg_struct message;
		    	message.crc = 0;
		    	// usekne prvni 2 znaky a ulozi
		    	message.data.assign(prichozi_data.substr(2));
		    	message.socket = (socket_t)prichozi_data.at(0);

		    	_wifi_incomming->push_back(message);
		    }




			prichozi_data.clear();
			_timer->reset();
		}

		/*
		 * ODCHOZI ZPRAVA DO WIFINY
		 */
		if(_wifi_outcomming->size()){

			// vyrobi tmp zpravu
			wifimsg_struct message;

			// vytahne si zacatek listu
			message = _wifi_outcomming->front();

			ByzanceLogger::debug("esp: !!! odchozi data do ESP, delka = %d, socket=%c, crc=%d\n", message.data.size(), message.socket, message.crc);

			// posle do wifiny typ socketu
			wifi.putc(message.socket);
			// posle do wifiny crc
			wifi.putc(message.crc);
			// posle do wifiny data
			for(i=0; i<message.data.size(); i++){
				wifi.putc(message.data.at(i));
			}

			// vymaze zacatek listu
			_wifi_outcomming->pop_front();

			wait_ms(200);
		}

        Thread::wait(1);

	}
}

/*
 * TODO: dokumentace
 */
//  Number of received bytes on success, negative error code on failure
int ESP8266::read(socket_t socket, string& data){

	if(_wifi_incomming->size()){

		wifimsg_struct message;

		// prectu a smazu posledni polozku z wifi bufferu
		message = _wifi_incomming->front();

		if(message.socket == socket){
			data.assign(message.data);
			_wifi_incomming->pop_front();
			return data.size();
		} else {
			// prichozi data jsou pro jiny socket
			return -1;
		}

	} else {
		// prichozi buffer je prazdny
		return -1;
	}
}

//  Number of received bytes on success, negative error code on failure
int ESP8266::read(socket_t socket, unsigned char* buffer, int len){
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

	ByzanceLogger::debug("esp: posilam do wifiny %d znaku\n", data.size());

	wifimsg_struct message;
	message.crc = 0;
	message.data.assign(data);
	message.socket = socket;

	_wifi_outcomming->push_back(message);

	return data.size();
}

int ESP8266::write(socket_t socket, unsigned char* buffer, int len){

	ByzanceLogger::debug("esp: posilam do wifiny %d znaku\n", len);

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
