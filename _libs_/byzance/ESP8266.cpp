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

Mutex mutex_incomming_esp;
Mutex mutex_outcomming_esp;

// do teto promenne si skladam kousky dat, co mi chodi ze seriovky
// TODO: to by melo byt v budoucnu predelane tak, aby se to nepocitalo do stacku
string	rx_msg;

deque<wifimsg_struct>	*ESP8266::_wifi_incomming;

bool timer_reset = 0;

Timer *ESP8266::_timer_rx;
Timer *ESP8266::_timer_msg;
Timer *ESP8266::_timeout_request;

bool ESP8266::_esp_enabled; // zapnul jsem ESP zvenku
bool ESP8266::_esp_running; // ESP skutecne bezi

bool ESP8266::_wifi_connected;

bool ESP8266::_mqtt_enabled;	// zapnul jsem mqtt zvenku
bool ESP8266::_mqtt_connected;	// skutecny stav mqtt v esp

bool ESP8266::_http_enabled; // zapnul jsem http zvenku
bool ESP8266::_http_running; // skutecny stav http v esp

char		*ESP8266::_fullid;
bool		 ESP8266::_fullid_valid;

char		*ESP8266::_mqtt_hostname; // hostname co mam nastavit do ESP
bool		 ESP8266::_mqtt_hostname_valid; // jestli je skutecne toto hostname nastaveno

uint32_t	 ESP8266::_mqtt_port; // port co mam nastavit do ESP
bool		 ESP8266::_mqtt_port_valid; // jestli je skutecne tento port nastaven

char		*ESP8266::_ip;
bool		 ESP8266::_ip_valid;

uint32_t	 ESP8266::_http_port;
bool		 ESP8266::_http_port_valid;

struct_wifi_module			ESP8266::_module;
struct_wifi_module_flags	ESP8266::_module_flags;

struct_wifi_credentials		*ESP8266::_credentials;
bool						ESP8266::_ssid_valid;
bool						ESP8266::_pass_valid;

uint16_t 	 ESP8266::_msg_counter;

#define		ESP_OUTCOMMING_MSG_DELAY	50
#define 	ESP_BUFFER_SIZE				128


// dvojity buffer na ESP_BUFFER_SIZE znaku
char buffer_rx[2][ESP_BUFFER_SIZE];
// pocitadlo platnych znaku pro kazdy buffer
int buffer_rx_cnt[2];
// pointer na data platneho bufferu
char *buffer_rx_ptr;
// prepinac mezi dvojitym buffererm
int buffer_rx_selector = 0;

// fronta acknowledge na odeslané zprávy
Queue<uint32_t, 16> queue_ack;

DigitalOut testpin(X01);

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

	// prijme znak do prislusneho bufferu
	buffer_rx[buffer_rx_selector][buffer_rx_cnt[buffer_rx_selector]] = wifi.getc();

	// je zaplneno mene nez 128 znaku - inkrementuju counter
	if(buffer_rx_cnt[buffer_rx_selector]<ESP_BUFFER_SIZE){

		buffer_rx_cnt[buffer_rx_selector]++;

	} else {

		//testpin = 1;

		// - aktualizuju pointer na data
		buffer_rx_ptr = buffer_rx[buffer_rx_selector];
		// - prepnu selector na novy buffer
		buffer_rx_selector = !buffer_rx_selector;
		// - vyresetuju novy buffer
		buffer_rx_cnt[buffer_rx_selector] = 0;

		ESP8266::_thread_communication->signal_set(0x01);
	}
}

/*
 * TODO: dokumentace
 */
int ESP8266::init(char* full_id, int baud){

	pinGP0 = 1;

	WIFI_INFO("esp: starting with baud = %d\n", baud);

	_fullid = full_id;

	_ip = new char[32];
	sprintf(_ip, "0.0.0.0");

	// vlákno zatím vždy využilo max XXXX bytů
	// dostane přiděleny XX KiB
	// todo: pořešit priority vláken
	ESP8266::_thread_communication	= new Thread(osPriorityRealtime, 1024);
	ESP8266::_thread_logic			= new Thread(osPriorityLow, 2048);

	ESP8266::_wifi_incomming	= new deque<wifimsg_struct>;
	//ESP8266::_wifi_outcomming	= new deque<wifimsg_struct>;

	wifi.baud(baud);
	wifi.attach(&ESP8266::wifi_received_char, Serial::RxIrq);

	rx_msg.reserve(1024);

	pinGP0 = 1;
	pinRst = 1;

	_timer_rx = new Timer();
	_timer_rx->start();

	_timer_msg = new Timer();
	_timer_msg->start();

	_timeout_request = new Timer();

	_esp_enabled	= 0;
	_esp_running	= 0;
	_wifi_connected	= 0;
	_mqtt_enabled	= 0;
	_mqtt_connected	= 0;
	_http_running	= 0;

	_msg_counter = 0;

	// bez techto vlaken nepobezi init_ll
	ESP8266::_thread_communication->start(&ESP8266::thread_communication);
	ESP8266::_thread_logic->start(&ESP8266::thread_logic);

	return 0;

}

bool ESP8266::running(void){
	return 0;
}

#define WIFICOMMAND_ESP_STATE	(const char*)"ESP/STATE"

int ESP8266::connect(struct_wifi_credentials *credentials, int timeout){

	Timer t_connect;
	Timer t_request;

	_credentials = credentials;

	t_connect.start();
	t_request.start();

	char cmd_buffer[128];

	bool request_sent;

	/*
	 * Determine if ESP8266 is physically connected and running
	 */
	request_sent = 0;
	sprintf(cmd_buffer, WIFICOMMAND_ESP_STATE);
	while(!_esp_running){

		// na začátku a každých 200 ms pošle request
		if((!request_sent)||(t_request.read_ms()>200)){
			WIFI_DEBUG("esp: connect: starting ESP, timeout = %d\n", t_connect.read_ms());
			write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
			WIFI_DEBUG("esp: connect: zapsal jsem data\n");
			t_request.reset();
			request_sent = 1;
		}

		if(t_connect.read_ms()>timeout){
			WIFI_WARNING("esp: connect: vyprsel cas na inicializaci\n");
			return -1;
		}

		Thread::wait(1);
	}

	WIFI_DEBUG("esp: connect: ESP is running, timeout = %d\n", t_connect.read_ms());

	/*
	 * Determine ESP MAC address
	 */
	request_sent = 0;
	sprintf(cmd_buffer, "ESP/MAC");
	while(!_module_flags.mac){

		// na začátku a každých 200 ms pošle request
		if((!request_sent)||(t_request.read_ms()>200)){
			WIFI_DEBUG("esp: connect: getting MAC ADDRESS, timeout = %d\n", t_connect.read_ms());
			write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
			WIFI_DEBUG("esp: connect: zapsal jsem data\n");
			t_request.reset();
			request_sent = 1;
		}

		if(t_connect.read_ms()>timeout){
			WIFI_WARNING("esp: connect: vyprsel cas na inicializaci\n");
			return -2;
		}

		Thread::wait(1);
	}

	WIFI_DEBUG("esp: connect: MAC = %s, timeout = %d\n", _mac_address, t_connect.read_ms());

	/*
	 * Determine firmware version
	 */
	request_sent = 0;
	sprintf(cmd_buffer, "ESP/FIRMWARE");
	while(!_module_flags.firmware){

		// na začátku a každých 200 ms pošle request
		if((!request_sent)||(t_request.read_ms()>200)){
			WIFI_DEBUG("esp: connect: getting FIRMWARE, timeout = %d\n", t_connect.read_ms());
			write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
			WIFI_DEBUG("esp: connect: zapsal jsem data\n");
			t_request.reset();
			request_sent = 1;
		}

		if(t_connect.read_ms()>timeout){
			WIFI_WARNING("esp: connect: vyprsel cas na inicializaci\n");
			return -3;
		}

		Thread::wait(1);
	}

	WIFI_DEBUG("esp: connect: FIRMWARE = %c%d.%d.%d, timeout = %d\n", _firmware[0], _firmware[1], _firmware[2], _firmware[3], t_connect.read_ms());

	/*
	 * Determine ESP ID
	 */
	request_sent = 0;
	sprintf(cmd_buffer, "ESP/ESPID");
	while(!_module_flags.espid){

		// na začátku a každých 200 ms pošle request
		if((!request_sent)||(t_request.read_ms()>200)){
			WIFI_DEBUG("esp: connect: getting ESPID, timeout = %d\n", t_connect.read_ms());
			write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
			//WIFI_DEBUG("esp: connect: zapsal jsem data\n");
			t_request.reset();
			request_sent = 1;
		}

		if(t_connect.read_ms()>timeout){
			WIFI_WARNING("esp: connect: vyprsel cas na inicializaci\n");
			return -4;
		}

		Thread::wait(1);
	}

	WIFI_DEBUG("esp: connect: ESPID = %d, timeout = %d\n", _espid, t_connect.read_ms());

	/*
	 * Determine FLASH ID
	 */
	request_sent = 0;
	sprintf(cmd_buffer, "ESP/FLASHID");
	while(!_module_flags.flashid){

		// na začátku a každých 200 ms pošle request
		if((!request_sent)||(t_request.read_ms()>200)){
			WIFI_DEBUG("esp: connect: getting FLASHID, timeout = %d\n", t_connect.read_ms());
			write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
			WIFI_DEBUG("esp: connect: zapsal jsem data\n");
			t_request.reset();
			request_sent = 1;
		}

		if(t_connect.read_ms()>timeout){
			WIFI_WARNING("esp: connect: vyprsel cas na inicializaci\n");
			return -5;
		}

		Thread::wait(1);
	}

	WIFI_DEBUG("esp: connect: FLASHID = %d, timeout = %d\n", _flashid, t_connect.read_ms());

	/*
	 * Determine ESP8266 external flash size
	 */
	request_sent = 0;
	sprintf(cmd_buffer, "ESP/FLASHSIZE");
	while(!_module_flags.flashsize){

		// na začátku a každých 200 ms pošle request
		if((!request_sent)||(t_request.read_ms()>200)){
			WIFI_DEBUG("esp: connect: getting FLASHSIZE, timeout = %d\n", t_connect.read_ms());
			write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
			WIFI_DEBUG("esp: connect: zapsal jsem data\n");
			t_request.reset();
			request_sent = 1;
		}

		if(t_connect.read_ms()>timeout){
			WIFI_WARNING("esp: connect: vyprsel cas na inicializaci\n");
			return -6;
		}

		Thread::wait(1);
	}

	WIFI_DEBUG("esp: connect: FLASHSIZE = %d, timeout = %d\n", _flashsize, t_connect.read_ms());

	/*
	 * Determine ESP8266 external flash speed
	 */
	request_sent = 0;
	sprintf(cmd_buffer, "ESP/FLASHSPEED");
	while(!_module_flags.flashspeed){

		// na začátku a každých 200 ms pošle request
		if((!request_sent)||(t_request.read_ms()>200)){
			WIFI_DEBUG("esp: connect: getting FLASHSPEED, timeout = %d\n", t_connect.read_ms());
			write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
			WIFI_DEBUG("esp: connect: zapsal jsem data\n");
			t_request.reset();
			request_sent = 1;
		}

		if(t_connect.read_ms()>timeout){
			WIFI_WARNING("esp: connect: vyprsel cas na inicializaci\n");
			return -7;
		}

		Thread::wait(1);
	}

	WIFI_DEBUG("esp: connect: FLASHSPEED = %d, timeout = %d\n", _flashspeed, t_connect.read_ms());

	/*
	 * Determine ESP8266 FULLID (should be the same as MCU full id)
	 */
	request_sent = 0;
	sprintf(cmd_buffer, "ESP/FULLID:%s", _fullid);
	while(!_fullid_valid){

		// na začátku a každých 200 ms pošle request
		if((!request_sent)||(t_request.read_ms()>200)){
			WIFI_DEBUG("esp: init_ll: getting FULLID, timeout = %d\n", t_connect.read_ms());
			write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
			WIFI_DEBUG("esp: connect: zapsal jsem data\n");
			t_request.reset();
			request_sent = 1;
		}

		if(t_connect.read_ms()>timeout){
			WIFI_WARNING("esp: connect: vyprsel cas na inicializaci\n");
			return -8;
		}

		Thread::wait(1);
	}

	WIFI_DEBUG("esp: connect: FULLID = %s, timeout = %d\n", _fullid, t_connect.read_ms());

	/*
	 * WIFI SSID
	 */
	request_sent = 0;
	sprintf(cmd_buffer, "WIFI/SSID:%s", _credentials->ssid);
	while(!_ssid_valid){

		// na začátku a každých 200 ms pošle request
		if((!request_sent)||(t_request.read_ms()>200)){
			WIFI_DEBUG("esp: connect: settings SSID, timeout = %d\n", t_connect.read_ms());
			write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
			WIFI_DEBUG("esp: connect: zapsal jsem data\n");
			t_request.reset();
			request_sent = 1;
		}

		if(t_connect.read_ms()>timeout){
			WIFI_WARNING("esp: connect: vyprsel cas na nastaveni SSID\n");
			return -2;
		}

		Thread::wait(1);
	}

	WIFI_DEBUG("esp: connect: SSID=%s, timeout = %d\n", _credentials->ssid, t_connect.read_ms());

	/*
	 * WIFI PASSWORD
	 */
	request_sent = 0;
	sprintf(cmd_buffer, "WIFI/PASS:%s", _credentials->pass);
	while(!_pass_valid){

		// na začátku a každých 200 ms pošle request
		if((!request_sent)||(t_request.read_ms()>200)){
			WIFI_DEBUG("esp: connect: settings PASS, timeout = %d\n", t_connect.read_ms());
			write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
			WIFI_DEBUG("esp: connect: zapsal jsem data\n");
			t_request.reset();
			request_sent = 1;
		}

		if(t_connect.read_ms()>timeout){
			WIFI_WARNING("esp: connect: vyprsel cas na nastaveni PASS\n");
			return -2;
		}

		Thread::wait(1);
	}

	WIFI_DEBUG("esp: connect: PASS=%s, timeout = %d\n", _credentials->pass, t_connect.read_ms());

	/*
	 * Connect wifi
	 */
	request_sent = 0;
	sprintf(cmd_buffer, "WIFI/CONNECT");
	while(!_wifi_connected){

		// na začátku a každých 5 s pošle request
		if((!request_sent)||(t_request.read_ms()>5000)){
			WIFI_DEBUG("esp: connect: connecting wifi, timeout = %d\n", t_connect.read_ms());
			write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
			WIFI_DEBUG("esp: connect: zapsal jsem data\n");
			t_request.reset();
			request_sent = 1;
		}

		if(t_connect.read_ms()>timeout){
			WIFI_WARNING("esp: connect: vyprsel cas na pripojeni WIFI\n");
			return -2;
		}

		Thread::wait(1);
	}

	WIFI_DEBUG("esp: connect: connected, timeout = %d\n", t_connect.read_ms());

	/*
	 * Determine WIFI IP address
	 */
	request_sent = 0;
	sprintf(cmd_buffer, "WIFI/IP");
	while(!_ip_valid){

		// na začátku a každých 200 ms pošle request
		if((!request_sent)||(t_request.read_ms()>200)){
			WIFI_DEBUG("esp: connect: getting IP ADDRESS, timeout = %d\n", t_connect.read_ms());
			write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
			WIFI_DEBUG("esp: connect: zapsal jsem data\n");
			t_request.reset();
			request_sent = 1;
		}

		if(t_connect.read_ms()>timeout){
			WIFI_WARNING("esp: connect: vyprsel cas na zjisteni IP adresy\n");
			return -2;
		}

		Thread::wait(1);
	}

	WIFI_DEBUG("esp: connect: IP = %s, timeout = %d\n", _ip, t_connect.read_ms());

	WIFI_INFO("esp: connect: WIFI cip je pripojen a nakonfigurovan\n", t_connect.read_ms());

	_esp_enabled = 1;

	return 0;
}

int ESP8266::connect_module(){

}

int ESP8266::connect_wifi(){

}

// 0 if ok, negative if error (stejne jako TCP socket)
int ESP8266::connect_mqtt(char* hostname, int port, int timeout){
	_mqtt_hostname	= hostname;
	_mqtt_port		= port;

	// wifi cip jeste nenabehl
	if(_esp_running == 0) {
		WIFI_DEBUG("esp: connect_mqtt: ESP cip jeste nebezi, zadost o pripojeni k MQTT zamitnuta\n");
		return -1;
	}

	if(_mqtt_connected){

		WIFI_INFO("esp: connect_mqtt: MQTT bezi z DRIVEJSKA\n");
		return 0;

	} else {

		WIFI_INFO("esp: connect_mqtt: neni pripojeno, pokusim se o pripojeni\n");

		Timer t_connect;
		Timer t_request;

		t_connect.start();
		t_request.start();

		char cmd_buffer[128];

		bool request_sent;

		request_sent = 0;
		sprintf(cmd_buffer, "MQTT/HOSTNAME:%s", _mqtt_hostname);
		while(!_mqtt_hostname_valid){

			// na začátku a každých 200 ms pošle request
			if((!request_sent)||(t_request.read_ms()>200)){
				WIFI_DEBUG("esp: connect_mqtt: setting mqtt hostname=%s, timeout = %d\n", _mqtt_hostname, t_connect.read_ms());
				write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
				WIFI_DEBUG("esp: connect_mqtt: zapsal jsem data\n");
				t_request.reset();
				request_sent = 1;
			}

			if(t_connect.read_ms()>timeout){
				return -1;
			}

			Thread::wait(1);
		}

		WIFI_DEBUG("esp: connect_mqtt: hostname nastaveno na %s, timeout = %d\n", _mqtt_hostname, t_connect.read_ms());

		request_sent = 0;
		sprintf(cmd_buffer, "MQTT/PORT:%u", (unsigned int)_mqtt_port);
		while(!_mqtt_port_valid){

			// na začátku a každých 200 ms pošle request
			if((!request_sent)||(t_request.read_ms()>200)){
				WIFI_DEBUG("esp: connect_mqtt: setting port = %u, timeout = %d\n", (unsigned int)_mqtt_port, t_connect.read_ms());
				write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
				WIFI_DEBUG("esp: connect_mqtt: zapsal jsem data\n");
				t_request.reset();
				request_sent = 1;
			}

			if(t_connect.read_ms()>timeout){
				return -2;
			}

			Thread::wait(1);
		}

		WIFI_DEBUG("esp: connect_mqtt: port nastaven na %u, timeout = %d\n", (unsigned int)_mqtt_port, t_connect.read_ms());

		request_sent = 0;
		sprintf(cmd_buffer, "MQTT:START");
		while(!_mqtt_connected){

			// na začátku a každých 200 ms pošle request
			if((!request_sent)||(t_request.read_ms()>200)){
				WIFI_DEBUG("esp: connect_mqtt: connecting to mqtt server, timeout = %d\n", t_connect.read_ms());
				write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
				WIFI_DEBUG("esp: connect_mqtt: zapsal jsem data\n");
				t_request.reset();
				request_sent = 1;
			}

			if(t_connect.read_ms()>timeout){
				return -3;
			}

			Thread::wait(1);
		}

		WIFI_INFO("esp: connect_mqtt: pripojeno na mqtt server, timeout = %d\n", t_connect.read_ms());

		_mqtt_enabled = 1;

		return 0;
	}

	return -4;
}

int ESP8266::start_http(int port, int timeout){

	_http_port		= port;

	Timer t_connect;
	Timer t_request;

	t_connect.start();
	t_request.start();

	char cmd_buffer[128];

	bool request_sent;

	request_sent = 0;
	sprintf(cmd_buffer, "HTTP/PORT:%d", port);
	while(!_http_port_valid){

		// na začátku a každých 200 ms pošle request
		if((!request_sent)||(t_request.read_ms()>200)){
			WIFI_DEBUG("esp: start_http: setting HTTP port to %d, timeout = %d\n", port, t_connect.read_ms());
			write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
			WIFI_DEBUG("esp: start_http: zapsal jsem data\n");
			t_request.reset();
			request_sent = 1;
		}

		if(t_connect.read_ms()>timeout){
			return -1;
		}

		Thread::wait(1);
	}

	WIFI_DEBUG("esp: start_http: http port is %d, timeout = %d\n", port, t_connect.read_ms());

	request_sent = 0;
	sprintf(cmd_buffer, "HTTP:START");
	while(!_http_running){

		// na začátku a každých 200 ms pošle request
		if((!request_sent)||(t_request.read_ms()>200)){
			WIFI_DEBUG("esp: init_ll: starting HTTP, timeout = %d\n", t_connect.read_ms());
			write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
			WIFI_DEBUG("esp: start_http: zapsal jsem data\n");
			t_request.reset();
			request_sent = 1;
		}

		if(t_connect.read_ms()>timeout){
			return -2;
		}

		Thread::wait(1);
	}

	WIFI_INFO("esp: init_ll: HTTP is running, timeout = %d\n", t_connect.read_ms());

	_http_enabled = 1;

	return 0;
}

bool ESP8266::get_module_info(struct_wifi_module *module){

	// check if all fields are valid
	if(!_module_flags.firmware) return 1;
	if(!_module_flags.mac) return 1;
	if(!_module_flags.espid) return 1;
	if(!_module_flags.flashid) return 1;
	if(!_module_flags.flashsize) return 1;
	if(!_module_flags.flashspeed) return 1;

	*module = _module;
	return 0;
}

const char* ESP8266::get_ip_address(){
	return _ip;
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

	_timeout_request->start();

	while(1){

		// pokud neni wifi cip inicializovany, kazdou sekundu se mu
		// pokusi poslat dotaz na state
		if((_esp_enabled == 1) && (_esp_running == 0)){

			// tady by mela byt cela connect procedura znova
			WIFI_WARNING("esp: logic: ESP se odpojilo, pokusim se ho znova automaticky nahodit\n");

			/*
			sprintf(cmd_buffer, "ESP/STATE");
			if(_timeout_request->read_ms()>1000){
				WIFI_INFO("esp: logic: poslal jsem zadost o nahozeni ESP\n");
				write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
				_timeout_request->reset();
			}
			*/

		} else if((_mqtt_enabled == 1) && (_mqtt_connected == 0)){

			WIFI_WARNING("esp: logic: MQTT se odpojilo, pokusim se ho znova automaticky nahodit\n");

			sprintf(cmd_buffer, "MQTT:START");
			if(_timeout_request->read_ms()>1000){
				WIFI_INFO("esp: logic: poslal jsem zadost o nahozeni MQTT\n");
				write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
				_timeout_request->reset();
			}

		} else if((_http_enabled == 1) && (_http_running == 0)){

			WIFI_WARNING("esp: logic: HTTP se odpojilo, pokusim se ho znova automaticky nahodit\n");

			sprintf(cmd_buffer, "HTTP:START");
			if(_timeout_request->read_ms()>1000){
				WIFI_INFO("esp: logic: poslal jsem zadost o nahozeni HTTP\n");
				write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
				_timeout_request->reset();
			}

		}

		/*
		 * PROHLEDAVANI PRICHOZICH COMMANDU
		 */
		if(mutex_incomming_esp.trylock()){

			if(_wifi_incomming->size()){

				WIFI_TRACE("esp: prichozi buffer ma %d zprav: %s\n", _wifi_incomming->size());;

				for(i=0; i<_wifi_incomming->size(); i++){

					// pokud neni prvek v listu command, skoci na dalsi prvek
					if(_wifi_incomming->at(i).socket != SOCKET_COMMAND){
						continue;
					}

					WIFI_TRACE("esp: vytazeno z bufferu: %s\n", _wifi_incomming->at(i).data.c_str());;

					if(_wifi_incomming->at(i).data.compare("WIFI/STATE:CONNECTED") == 0){

						WIFI_INFO("esp: prijato: WIFI connected\n");
						_wifi_connected = 1;

					} else if(_wifi_incomming->at(i).data.compare("WIFI/STATE:DISCONNECTED") == 0){

						WIFI_INFO("esp: prijato: WIFI disconnected\n");
						_wifi_connected = 0;
						_mqtt_connected = 0;
						_http_running = 0;

					} else if(_wifi_incomming->at(i).data.compare("MQTT/STATE:CONNECTED") == 0){

						WIFI_INFO("esp: prijato: MQTT connected\n");
						_mqtt_connected = 1;

					} else if(_wifi_incomming->at(i).data.compare("MQTT/STATE:DISCONNECTED") == 0){

						WIFI_INFO("esp: prijato: MQTT disconnected\n");
						_mqtt_connected = 0;

					} else if(_wifi_incomming->at(i).data.compare("HTTP/STATE:RUNNING") == 0){

						WIFI_INFO("esp: prijato: HTTP running\n");
						_http_running = 1;

					} else if(_wifi_incomming->at(i).data.compare("HTTP/STATE:DEAD") == 0){

						WIFI_INFO("esp: prijato: HTTP dead\n");
						_http_running = 0;

					} else if(_wifi_incomming->at(i).data.compare("FLASH/STATE:RUNNING") == 0){

						WIFI_DEBUG("esp: prijato: flash start\n");
						_esp_running = 0;
						_wifi_connected = 0;
						_mqtt_connected = 0;
						_http_running = 0;
						_mqtt_hostname_valid = 0;
						_mqtt_port_valid = 0;
						_http_port_valid = 0;

					} else if(_wifi_incomming->at(i).data.compare("FLASH/STATE:END") == 0){

						WIFI_DEBUG("esp: prijato: flash end\n");
						_esp_running = 0;
						_wifi_connected = 0;
						_mqtt_connected = 0;
						_http_running = 0;
						_mqtt_hostname_valid = 0;
						_mqtt_port_valid = 0;
						_http_port_valid = 0;

					} else if(_wifi_incomming->at(i).data.substr(0,8).compare("WIFI/IP:") == 0){

						WIFI_DEBUG("esp: prijato: IP adresa = %s\n", _wifi_incomming->at(i).data.substr(8).c_str());
						strcpy(_ip, _wifi_incomming->at(i).data.substr(8).c_str());
						_ip_valid = 1;

					} else if(_wifi_incomming->at(i).data.substr(0,13).compare("ESP/FIRMWARE:") == 0){

						string ver;
						string subver;
						ver.assign(_wifi_incomming->at(i).data.substr(13).c_str());

						WIFI_DEBUG("esp: prijato: firmware = %s\n", ver.c_str());

						// todo: name se fejkuje na "W"
						_module.firmware_name='W';
						get_subpart(ver, subver, 1, '.');
						_module.firmware_major=atoi(subver.c_str());
						get_subpart(ver, subver, 2, '.');
						_module.firmware_minor=atoi(subver.c_str());
						get_subpart(ver, subver, 3, '.');
						_module.firmware_patch=atoi(subver.c_str());

						WIFI_DEBUG("esp: prijato: firmware = %c%d.%d.%d\n", _firmware[0], _firmware[1], _firmware[2], _firmware[3]);

						_module_flags.firmware = 1;

					} else if(_wifi_incomming->at(i).data.substr(0,8).compare("ESP/MAC:") == 0){

						WIFI_DEBUG("esp: prijato: MAC adresa = %s\n", _wifi_incomming->at(i).data.substr(8).c_str());
						strcpy(_module.mac, _wifi_incomming->at(i).data.substr(8).c_str());
						_module_flags.mac = 1;

					} else if(_wifi_incomming->at(i).data.substr(0,17).compare("ESP/STATE:RUNNING") == 0){

						WIFI_DEBUG("esp: prijato: wifi is running!!!\n");
						_esp_running = 1;

					} else if(_wifi_incomming->at(i).data.substr(0,10).compare("ESP/ESPID:") == 0){

						WIFI_DEBUG("esp: prijato: ESPID MATCH\n");

						_module.espid = atoi(_wifi_incomming->at(i).data.substr(10).c_str());
						WIFI_DEBUG("esp: prijato: espid = %d\n", _espid);

						_module_flags.espid = 1;

					} else if(_wifi_incomming->at(i).data.substr(0,12).compare("ESP/FLASHID:") == 0){

						WIFI_DEBUG("esp: prijato: FLASHID MATCH\n");

						_module.flashid = atoi(_wifi_incomming->at(i).data.substr(12).c_str());
						WIFI_DEBUG("esp: prijato: flashid = %d\n", _flashid);

						_module_flags.flashid = 1;

					} else if(_wifi_incomming->at(i).data.substr(0,14).compare("ESP/FLASHSIZE:") == 0){

						WIFI_DEBUG("esp: prijato: FLASHSIZE MATCH\n");

						_module.flashsize = atoi(_wifi_incomming->at(i).data.substr(14).c_str());
						WIFI_DEBUG("esp: prijato: flashsize = %d\n", _flashsize);

						_module_flags.flashsize = 1;

					} else if(_wifi_incomming->at(i).data.substr(0,15).compare("ESP/FLASHSPEED:") == 0){

						WIFI_DEBUG("esp: prijato: FLASHSPEED MATCH\n");

						_module.flashspeed = atoi(_wifi_incomming->at(i).data.substr(15).c_str());
						WIFI_DEBUG("esp: prijato: espid = %d\n", _flashspeed);
						_module_flags.flashspeed = 1;

					} else if(_wifi_incomming->at(i).data.substr(0,11).compare("ESP/FULLID:") == 0){

						WIFI_DEBUG("esp: prijato: fullid = %s\n", _wifi_incomming->at(i).data.substr(11).c_str());

						if(strcmp(_fullid, _wifi_incomming->at(i).data.substr(11).c_str()) == 0){
							WIFI_DEBUG("esp: prijato: FULLID V ESP NASTAVENO\n");
							_fullid_valid = 1;
						} else {
							WIFI_DEBUG("esp: prijato: FULLID V ESP NEVALIDNI\n");
							_fullid_valid = 0;
						}

					} else if(_wifi_incomming->at(i).data.substr(0,14).compare("MQTT/HOSTNAME:") == 0){

						WIFI_DEBUG("esp: prijato: hostname = %s\n", _wifi_incomming->at(i).data.substr(14).c_str());

						if(strcmp(_mqtt_hostname, _wifi_incomming->at(i).data.substr(14).c_str()) == 0){
							WIFI_DEBUG("esp: prijato: MQTT HOSTNAME V ESP NASTAVENO\n");
							_mqtt_hostname_valid = 1;
						} else {
							WIFI_DEBUG("esp: prijato: MQTT HOSTNAME V ESP NEVALIDNI\n");
							_mqtt_hostname_valid = 0;
						}

					} else if(_wifi_incomming->at(i).data.substr(0,10).compare("MQTT/PORT:") == 0){

						WIFI_DEBUG("esp: prijato: MQTT PORT MATCH\n");

						uint32_t tmp32 = atoi(_wifi_incomming->at(i).data.substr(10).c_str());
						WIFI_DEBUG("esp: prijato: port = %d\n", tmp32);

						if(tmp32 == ESP8266::_mqtt_port){
							WIFI_DEBUG("esp: prijato: MQTT PORT V ESP NASTAVEN\n");
							_mqtt_port_valid = 1;
						} else {
							WIFI_DEBUG("esp: prijato: MQTT PORT V ESP NEVALIDNI\n");
							_mqtt_port_valid = 0;
						}

					} else if(_wifi_incomming->at(i).data.substr(0,10).compare("HTTP/PORT:") == 0){

						WIFI_DEBUG("esp: prijato: HTTP PORT MATCH\n");

						uint32_t tmp32 = atoi(_wifi_incomming->at(i).data.substr(10).c_str());
						WIFI_DEBUG("esp: prijato: http port = %d\n", tmp32);

						if(tmp32 == ESP8266::_http_port){
							WIFI_DEBUG("esp: prijato: HTTP PORT V ESP NASTAVEN\n");
							_http_port_valid = 1;
						} else {
							WIFI_DEBUG("esp: prijato: HTTP PORT V ESP NEVALIDNI\n");
							_http_port_valid = 0;
						}

					// WIFI SSID
					} else if(_wifi_incomming->at(i).data.substr(0,10).compare("WIFI/SSID:") == 0){

						WIFI_DEBUG("esp: prijato: SSID = %s\n", _wifi_incomming->at(i).data.substr(10).c_str());

						if(strcmp(_credentials->ssid, _wifi_incomming->at(i).data.substr(10).c_str()) == 0){
							WIFI_DEBUG("esp: prijato: SSID V ESP NASTAVENO\n");
							_ssid_valid = 1;
						} else {
							WIFI_DEBUG("esp: prijato: SSID V ESP NEVALIDNI\n");
							_ssid_valid = 0;
						}

					// WIFI PASSWORD
					} else if(_wifi_incomming->at(i).data.substr(0,10).compare("WIFI/PASS:") == 0){

						WIFI_DEBUG("esp: prijato: PASS = %s\n", _wifi_incomming->at(i).data.substr(10).c_str());

						if(strcmp(_credentials->pass, _wifi_incomming->at(i).data.substr(10).c_str()) == 0){
							WIFI_DEBUG("esp: prijato: PASS V ESP NASTAVENO\n");
							_pass_valid = 1;
						} else {
							WIFI_DEBUG("esp: prijato: PASS V ESP NEVALIDNI\n");
							_pass_valid = 0;
						}

					} else {

						WIFI_ERROR("!!!!!!!! esp: prijato: unknown command = %s, len = %d!!!!!!!!!\n", _wifi_incomming->at(i).data.c_str(), _wifi_incomming->at(i).data.size());

					}

					_wifi_incomming->erase(_wifi_incomming->begin() + i);
				}
			}
			mutex_incomming_esp.unlock();
		}

        Thread::wait(1);

	}
}

/*
 * TODO: dokumentace
 */
void ESP8266::thread_communication() {

	while(1){

		/*
		 * INFO:
		 *  - pri 921600 baud trva prijem jednoho znaku 10.85 mikrosekund
		 *  - pokud je buffer velky 128 znaku, trva jeho naplneni 1.389 ms
		 *
		 * Pockam na signal 2 ms (i s rezervou).
		 * Pokud do te doby neprijde signal, ze je buffer plny, podivam se potom na buffer.
		 * Pokud to ma nejakou velikost, pridam to k bufferu ke zpracovani.
		 *
		 * Pokud do 10 ms neprijde vic dat za sebou, prohlasim buffer za ukonceny a predam ho dal ke zpracovani.
		 */

		osEvent evt = Thread::signal_wait(0x01, 1);

		// přišel signál, to znamená, že je buffer plný
		if(evt.value.signals & 0x01){
			//WIFI_WARNING("SIG, cnt = %d\n", buffer_rx_cnt[!buffer_rx_selector]);
			//testpin = 0;

			// pri prichozim kousku dat si ho nekam ulozim a resetuju bezici timer
			rx_msg.append(buffer_rx_ptr, buffer_rx_cnt[!buffer_rx_selector]);
			_timer_rx->reset();

		// signál nepřišel, podivam se aspon tak na buffer
		} else {


			// neco v bufferu je
			if(buffer_rx_cnt[buffer_rx_selector]){

				// todo: nicemu nepomohlo disable IRQ
				// ale nicemu to asi neuskodi
				NVIC_DisableIRQ(USART6_IRQn);
				// - aktualizuju pointer na data
				buffer_rx_ptr = buffer_rx[buffer_rx_selector];
				// prepnu prijem na druhy buffer
				buffer_rx_selector=!buffer_rx_selector;
				// vynuluju novy prepnuty counter
				buffer_rx_cnt[buffer_rx_selector] = 0x00;
				NVIC_EnableIRQ(USART6_IRQn);

				//WIFI_WARNING("OLD, cnt = %d\n", buffer_rx_cnt[!buffer_rx_selector]);

				// pri prichozim kousku dat si ho nekam ulozim a resetuju bezici timer
				rx_msg.append(buffer_rx_ptr, buffer_rx_cnt[!buffer_rx_selector]);
				_timer_rx->reset();


			}


		}

		/*
		if(rx_msg.size()){
			WIFI_WARNING("esp: communication: rx_msg SIZE!!!\n");
		}
		*/

		if(mutex_incomming_esp.trylock()){

			//WIFI_WARNING("ESP: communication: mutex se zamknul\n");

			// par ms uz neprisly zadne data a zaroven jich mam par nabufferovanych
			if((_timer_rx->read_ms()>10) && (rx_msg.size())){

				WIFI_TRACE("ESP: budu zapisovat do bufferu %d znaku\n", rx_msg.size());

				// zahazuje kratke zpravy
				if(rx_msg.size()<=8) {
					WIFI_ERROR("ESP: communication zahozena kratka prichozi zprava (len=%d)\n", rx_msg.size());

				// uklada dlouhe zpravy
				} else {

					// parsuje zname zpravy
					if((rx_msg.at(0)=='M') || (rx_msg.at(0)=='H') || (rx_msg.at(0)=='C') || (rx_msg.at(0)=='A')){

						WIFI_TRACE("esp: prichozi data z ESP, delka = %d, socket = %c\n", rx_msg.size(), rx_msg.at(0));

						uint32_t i = 0;

						//
						uint16_t crc_expected = 0;
						uint16_t crc_received = 0;

						//WIFI_DEBUG("esp: rx_chunk(1) = 0x%02X, rx_chunk(2) = 0x%02X\n", rx_chunk.at(2), rx_chunk.at(3));

						crc_expected  = rx_msg.at(2)<<8;
						crc_expected |= rx_msg.at(3);

						wifimsg_struct message;
						// usekne prvnich 8 znaku a ulozi
						message.data.assign(rx_msg.substr(8));
						message.socket = (socket_t)rx_msg.at(0);

						for(i=0; i<message.data.size(); i++){
							crc_received ^= message.data.at(i);
						}

						uint16_t len_expected;
						uint16_t counter_received;

						len_expected  = rx_msg.at(4)<<8;
						len_expected |= rx_msg.at(5);

						counter_received  = rx_msg.at(6)<<8;
						counter_received |= rx_msg.at(7);

						if(message.data.size()!=len_expected){

							WIFI_ERROR("esp: >>>>>>>>>>>>>   prislo mi neco rozbiteho; len_expected = %d, len_received = %d\n", len_expected, message.data.size());

						} else if(crc_received!=crc_expected) {

							WIFI_ERROR("esp: >>>>>>>>>>>>>    prislo mi neco rozbiteho; crc_received = 0x%04X, crc_expected = 0x%04X\n", crc_received, crc_expected);

						} else {

							// prislo cokoliv jineho nez ACK - ulozim a poslu na to ACK
							if(rx_msg.at(0)!=SOCKET_ACK){

								// pokousim se poslat acknowledge
								int rc = 0;
								char buffer_ack[16];
								sprintf(buffer_ack, "%d", counter_received);
								rc = write_ll(SOCKET_ACK, buffer_ack, strlen(buffer_ack));

								if(rc == strlen(buffer_ack)){
									WIFI_TRACE("esp: communication: podarilo se poslat ACK, pridavam prichozi data do bufferu\n");
									_wifi_incomming->push_back(message);
								} else {
									WIFI_ERROR("esp: communication: NEpodarilo se poslat ACK, zahazuju prichozi zpravu\n");
								}

							// prisel ACK - vypisu
							} else {
								uint32_t tmp32 = 0;
								tmp32 = atoi(message.data.c_str());

								WIFI_TRACE("esp: prisel mi ack na zpravu %d\n", tmp32);

								// pridam prichozi ACK do fronty acknowledgi, pak si to vyzvednu jinde
								queue_ack.put(&tmp32);
							}
						}
					}
				}

				WIFI_TRACE("esp: budu cleanovat zpravu a resetovat timer\n");

				_timer_rx->reset();
				rx_msg.clear();

				WIFI_TRACE("esp: zapsano do bufferu\n");

			// konec timeru a overovani velikosti
			} else {
				//WIFI_WARNING("esp: communication: neni velikost nebo timer\n");
			}

			mutex_incomming_esp.unlock();

		} else {
			/*
			if(rx_msg.size()){
				WIFI_ERROR("esp: communication: nepodarilo se locknout mutex a ve zprave neco zbylo\n");
			}

			if(_timer_rx->read_ms()>10){
				WIFI_ERROR("esp: communication: timer expiroval = %d ms\n", _timer_rx->read_ms());
			}
			*/

			/*
			if((_timer_rx->read_ms()>10) && (rx_msg.size())){
				WIFI_ERROR("esp: communication: stalo se to co nemelo = %d ms\n");
			}
			*/
		}

		//Thread::wait(10);
	} /* konec while */
}/* konec threadu */

bool ESP8266::readable(){

	if(mutex_incomming_esp.trylock()){
		if(_wifi_incomming->size()){
			mutex_incomming_esp.unlock();
			return 1;
		} else {
			mutex_incomming_esp.unlock();
			return 0;
		}
	}

	return 0;
}

bool ESP8266::readable(socket_t socket){

	if(mutex_incomming_esp.trylock()){
		uint32_t i;

		// pokud neco v bufferu je
		if(_wifi_incomming->size()){

			// jdu polozku po polozce a divam se, jestli patri do konrektniho socketu
			for(i=0; i<_wifi_incomming->size(); i++){
				if(_wifi_incomming->at(i).socket == socket){
					// pokud je alespon jedna zprava pro dany socket, vratim true
					mutex_incomming_esp.unlock();
					return 1;
				}
			}
		}

		mutex_incomming_esp.unlock();
	}

	return 0;

}

int ESP8266::pending(){

	return _wifi_incomming->size();
}

int ESP8266::pending(socket_t socket){

	if(mutex_incomming_esp.trylock()){
		int tmp = 0;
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

		mutex_incomming_esp.unlock();

		return tmp;
	}

	// vratim pocet zprav, ktere patri danemu socketu
	return 0;

}

/*
 * TODO: dokumentace
 */
//  Number of received bytes on success, negative error code on failure
int ESP8266::read(socket_t socket, string& data){

	if(_esp_running == 0){
		WIFI_DEBUG("ESP: cip jeste nebezi, odmitam jakekoliv cteni\n");
		return -1;
	}

	if((socket==SOCKET_MQTT) && (_mqtt_connected==0)){
		WIFI_DEBUG("ESP: mqtt jeste neni ready, odmitam MQTT cteni\n");
		return -2;
	}

	if((socket==SOCKET_HTTP) && (_http_running==0)){
		WIFI_DEBUG("ESP: http jeste neni ready, odmitam HTTP cteni\n");
		return -3;
	}

	testpin = 1;

	if(mutex_incomming_esp.trylock()){

		uint32_t i = 0;
		//wifimsg_struct message;

		//WIFI_DEBUG("esp: zkousim cist packet\n");

		if(_wifi_incomming->size()){

			for(i=0; i<_wifi_incomming->size(); i++){

				// prectu prvni polozku z wifi bufferu

				if(_wifi_incomming->at(i).socket == socket){
					data.assign(_wifi_incomming->at(i).data);

					// smazu prvni polozku
					_wifi_incomming->pop_front();

					WIFI_DEBUG("esp: 1 precetl jsem %d znaku\n", data.size());
					testpin = 0;

					mutex_incomming_esp.unlock();

					return data.size();
				}
			}
		}

		mutex_incomming_esp.unlock();

	} else {
		//WIFI_ERROR("esp: read: zamknuto\n");
	}

	testpin = 0;

	// prichozi buffer je prazdny
	return 0;
}

//  Number of received bytes on success, negative error code on failure
int ESP8266::read(socket_t socket, char* buffer, int len){

	if(_esp_running == 0){
		WIFI_DEBUG("ESP: cip jeste nebezi, odmitam jakekoliv cteni\n");
		return -1;
	}

	if((socket==SOCKET_MQTT) && (_mqtt_connected==0)){
		WIFI_DEBUG("ESP: mqtt jeste neni ready, odmitam MQTT cteni\n");
		return -2;
	}

	if((socket==SOCKET_HTTP) && (_http_running==0)){
		WIFI_DEBUG("ESP: http jeste neni ready, odmitam HTTP cteni\n");
		return -3;
	}

	if(mutex_incomming_esp.trylock()){

		uint32_t i = 0;

		//WIFI_DEBUG("esp: zkousim cist packet\n");
		//Thread::wait(1);

		testpin = 1;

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

					WIFI_DEBUG("esp: 2 precetl jsem %d znaku\n", skutecnadelka);

					testpin = 0;

					// vratim skutecnou platnou delku dat, co jsem cetl
					mutex_incomming_esp.unlock();

					return skutecnadelka;

				}
			}
		}

		mutex_incomming_esp.unlock();

	} else {
		//WIFI_ERROR("esp: read: zamknuto\n");
	}

	testpin = 0;

	return 0;
}


/*
 * TODO: dokumentace
 * TODO: návratová hodnota
 */
// Number of sent bytes on success, negative error code on failure
int ESP8266::write(socket_t socket, string data){

	if(_esp_running == 0){
		WIFI_DEBUG("ESP: cip jeste nebezi, odmitam jakykoliv zapis\n");
		return -1;
	}

	if((socket==SOCKET_MQTT) && (_mqtt_connected==0)){
		WIFI_DEBUG("ESP: mqtt jeste neni ready, odmitam MQTT zapis\n");
		return -2;
	}

	if((socket==SOCKET_HTTP) && (_http_running==0)){
		WIFI_DEBUG("ESP: http jeste neni ready, odmitam HTTP zapis\n");
		return -3;
	}

	int rc = 0;
	rc = write_ll(socket, (char*)data.c_str(), data.size());

	return rc;

}

/*
 * TODO: dokumentace
 * TODO: návratová hodnota
 */
// Number of sent bytes on success, negative error code on failure
int ESP8266::write(socket_t socket, const char* buffer, int len){

	if(_esp_running == 0){
		WIFI_TRACE("ESP: cip jeste nebezi, odmitam jakykoliv zapis\n");
		return -1;
	}

	if((socket==SOCKET_MQTT) && (_mqtt_connected==0)){
		WIFI_TRACE("ESP: mqtt jeste neni ready, odmitam MQTT zapis\n");
		return -2;
	}

	if((socket==SOCKET_HTTP) && (_http_running==0)){
		WIFI_TRACE("ESP: http jeste neni ready, odmitam HTTP zapis\n");
		return -3;
	}

	int rc = 0;
	rc = write_ll(socket, (char*)buffer, len);

	return rc;
}

/*
 * TODO: dokumentace
 * TODO: návratová hodnota
 */
int ESP8266::write_ll(socket_t socket, char* buffer, uint32_t len, int timeout){

	//WIFI_TRACE("ESP: write_ll: snazim se odeslat len = %d\n", len);

	if(mutex_outcomming_esp.trylock()){

		// pokud od odeslani posledni zpravy uplynulo mene nez ESP_OUTCOMMING_MSG_DELAY,
		// tak si cekaci rutina dopocita cekani prave na ESP_OUTCOMMING_MSG_DELAY
		if(_timer_msg->read_ms()<ESP_OUTCOMMING_MSG_DELAY){
			WIFI_TRACE("ESP: write_ll: cekam jeste %d ms\n", ESP_OUTCOMMING_MSG_DELAY-_timer_msg->read_ms());
			Thread::wait(ESP_OUTCOMMING_MSG_DELAY-_timer_msg->read_ms());
		} else {
			WIFI_TRACE("ESP: write_ll: necekam\n");
		}

		Timer _timer_ack;

		uint32_t i = 0;

		int totaltime = 0;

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

		// pustim timer, ktery meri, jak rychle prisla odpoved
		_timer_ack.start();

		do{

			// posle do wifiny typ socketu
			wifi.putc(socket);
			// future
			wifi.putc(0x00);

			uint16_t crc = 0;

			for(i=0; i<len; i++){
				crc^=buffer[i];
			}

			//WIFI_DEBUG("esp: odesilane CRC bude = 0x%04X\n", crc);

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


			// vyresetuje globalni odesilaci timer, co meri rozestupy mezi odeslanyma zpravama
			_timer_msg->reset();

			// poslal jsem ACK a necekam na jeho potvrzeni
			if(socket==SOCKET_ACK){

				// funkce odemkne mutex a vrati delku ACK packetu
				WIFI_TRACE("esp: odesilani: odeslal jsem ACK na zpravu %s a vracim %d\n", buffer, len);
				mutex_outcomming_esp.unlock();
				return len;

			// poslal jsem nejake data a jeste budu cekat na jejich potvrzeni
			} else {

				WIFI_DEBUG("esp: odesilani: poslal jsem data s cislem %d, totaltime = %d\n", _msg_counter, totaltime);
				//WIFI_INFO("esp: odesilani: cekam na potvrzeni\n");

				// u dat čekám 100ms na odpověď
				// todo: udělat čekani variabilni podle delky dat
				osEvent evt = queue_ack.get(100);

				// prišel ACK
				if (evt.status == osEventMessage) {
					uint32_t num;
					// TODO: jde to i bez memcpy
					memcpy(&num, (uint32_t*)(evt.value.p), 4);

					// prislo potvrzeni stejne zpravy
					if(num == _msg_counter){

						WIFI_DEBUG(">>> esp: odesilani: zprava %d byla potvrzena za %u ms, totaltime = %d\n", _msg_counter, _timer_ack.read_ms(), totaltime);

						_msg_counter++;

						// odesilana zprava byla protistranou potvrzena
						// odemykam mutex a vracim pocet odeslanych dat
						mutex_outcomming_esp.unlock();
						WIFI_TRACE("ESP: odeslani: probehlo, vracim %d, totaltime = %d\n", len, totaltime);
						return len;

					// přišlo potvrzení jiné zprávy
					// cyklus se otoci posle zpravu znova, pokud ma cas
					} else {

						WIFI_WARNING(">>> esp: odesilani: zprava %d NEbyla potvrzena za %u ms (misto ni %u), totaltime = %d\n", _msg_counter, _timer_ack.read_ms(), num, totaltime);
					}

				// neprisel ACK v dobe kdy mel
				// cyklus se otoci posle zpravu znova, pokud ma cas
				} else {
					WIFI_WARNING("esp: odesilani: zprava %d timeout, totaltime = %d\n", _msg_counter, totaltime);
				}
			}

			// vypocitam si, jak dlouho zatim plni funkce pozadavek
			totaltime+=_timer_ack.read_ms();

			// vyresetuje lokalni timer, co meri, za jak dlouho od zacatku vysilani prisel ACK
			_timer_ack.reset();

		} while(totaltime<=timeout);

		mutex_outcomming_esp.unlock();

		WIFI_ERROR("ESP: odeslani: neprobehlo protoze vyprsel cas, totaltime = %d, timeout = %d, vracim 0\n", totaltime, timeout);

		return -1;

	} else {

		WIFI_WARNING("ESP: odeslani: NEPROBEHLO (%d znaku), zamkle vlakno\n", len);
		// todo: co vracet, pokud je zamkle vlakno?
		// 0 jakoze nic neodeslano, nebo nejake zaporne cislo?
		return 0;
	}

	return -1;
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
Thread::State ESP8266::get_state_communication(void) {
	return _thread_communication->get_state();
}

/*
 * TODO: dokumentace
 */
osPriority ESP8266::get_priority_communication(void) {
	return _thread_communication->get_priority();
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

/*
 * TODO: dokumentace
 */
Thread::State ESP8266::get_state_logic(void) {
	return _thread_logic->get_state();
}

/*
 * TODO: dokumentace
 */
osPriority ESP8266::get_priority_logic(void) {
	return _thread_logic->get_priority();
}

#endif
