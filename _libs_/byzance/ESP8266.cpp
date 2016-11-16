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
list<string>	prichozi_buffer;
char posledni[4];

list<wifimsg_struct>	*ESP8266::_wifi_outcomming;
list<wifimsg_struct>	*ESP8266::_wifi_incomming;

Timer t;

/*
 * serial RX interrupt callback
 */
/*
 * TODO: dokumentace
 */
void ESP8266::wifi_received_char() {

	c = wifi.getc();

	// uklada si posledni 4 znaky
	posledni[3] = posledni[2];
	posledni[2] = posledni[1];
	posledni[1] = posledni[0];
	posledni[0] = c;

	// posledni znaky byly \r\n\r\n = konec http requestu
	// data se useknou jako nova zprava a pridaji do bufferu ke zpracovani
	if((posledni[0]==0x0a) && (posledni[1]==0x0d) && (posledni[2]==0x0a) && (posledni[3]==0x0d)){
		// pridavame na zacatek, odebirat budeme z konce
		prichozi_buffer.push_front(prichozi_data);
		prichozi_data.clear();
	} else {
		prichozi_data+=c;
	}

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

	wifi.baud(921600);
	wifi.attach(&ESP8266::wifi_received_char, Serial::RxIrq);

	prichozi_data.reserve(1024);

	pinGP0 = 1;
	pinRst = 1;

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

		/*
		 * ODCHOZI ZPRAVA DO WIFINY
		 */
		if(_wifi_outcomming->size()){

			// vyrobi tmp zpravu
			wifimsg_struct message;

			// vytahne si zacatek listu
			message = _wifi_outcomming->front();

			ByzanceLogger::debug("esp: data do wifi cipu, size = %d, socket=%c, crc=%d", message.data.size(), message.socket, message.crc);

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
uint32_t ESP8266::read(string& data){

	if(prichozi_buffer.size()){

		// prectu a smazu posledni polozku z wifi bufferu
		data = prichozi_buffer.back();
		prichozi_buffer.pop_back();

		return data.length();
	} else {
		return 0;
	}

}

/*
 * TODO: byla by pekna pretizena funkce read a write, ktera by mela parametry char* buffer a size_t len
 */

/*
 * TODO: dokumentace
 * TODO: návratová hodnota
 */
uint32_t ESP8266::write(socket_t socket, string data){

	uint32_t i;

	/*
	 * pozor, data muzou byt binarni, proto je nutne je odesilat po jednom a pouzivat data.size misto length
	 * TODO: vymyslet to tak, aby se to nemuselo posilat cyklem a zaroven to slo binarne
	 */

	ByzanceLogger::debug("esp: posilam do wifiny %d znaku\n", data.size());

	/*
	for(i=0; i<data.size(); i++){
		wifi.putc(data.at(i));
	}
	*/

	wifimsg_struct message;
	message.crc = 0;
	message.data.assign(data);
	message.socket = socket;

	_wifi_outcomming->push_back(message);

	return 0;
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
