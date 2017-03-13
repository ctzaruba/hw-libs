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

deque<wifimsg_struct>	*ESP8266::_wifi_incomming;

bool timer_reset = 0;

Timer *ESP8266::_timer_rx;
Timer *ESP8266::_timer_msg;
Timer *ESP8266::_timeout_request;

bool ESP8266::_esp_enabled; // zapnul jsem ESP zvenku
bool ESP8266::_esp_running; // ESP skutecne bezi

bool ESP8266::_wifi_enabled;
bool ESP8266::_wifi_connected;

bool ESP8266::_credentials_changed;
bool ESP8266::_credentials_changed_valid;

bool ESP8266::_mqtt_enabled;	// zapnul jsem mqtt zvenku
bool ESP8266::_mqtt_connected;	// skutecny stav mqtt v esp

bool ESP8266::_http_enabled; // zapnul jsem http zvenku
bool ESP8266::_http_running; // skutecny stav http v esp

char		*ESP8266::_fullid;
//bool		 ESP8266::_fullid_valid;

char		*ESP8266::_mqtt_hostname; // hostname co mam nastavit do ESP
uint32_t	 ESP8266::_mqtt_port; // port co mam nastavit do ESP

uint32_t	 ESP8266::_http_port;

char		*ESP8266::_ip;
//bool		 ESP8266::_ip_valid;



struct_wifi_module			ESP8266::_module;
struct_wifi_module_flags	ESP8266::_module_flags;

struct_wifi_credentials		*ESP8266::_credentials;
//bool						ESP8266::_ssid_valid;
//bool						ESP8266::_pass_valid;

uint16_t 	 ESP8266::_msg_counter;

// jak dlouhe jsou rozestupy mezi odesilanyma zpravama
// musi to byt VETSI cislo, nez CHARACTER_TIME_DIFF_INCOMMING v ESP
// teoreticky by melo stacit max 20
#define		ESP_OUTCOMMING_MSG_DELAY	(int)200

// jak dlouha musi byt dira mezi dvema prichozima zpravama, aby byly vyhodnoceny jako dve a ne jedna
// musi to byt MENSI cislo, nez CHARACTER_TIME_DIFF_OUTCOMMING v ESP
#define 	ESP_MESSAGE_TIME_DIFF		5

// do jakeho casu musi prijit potvrzeni na acknowledge
// staci 50
#define		ESP_ACKNOWLEDGE_TIMEOUT		200

// velikost jedné části dvojitého bufferu
// melo by stacit 128
#define 	ESP_BUFFER_SIZE				256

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

//DigitalOut testpin(X01);

/*
 * serial RX interrupt callback
 */
/*
 * TODO: dokumentace
 */
void ESP8266::wifi_received_char() {

	//testpin = 1;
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

	//testpin = 0;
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

	pinGP0 = 1;
	pinRst = 1;

	_timer_rx = new Timer();
	_timer_rx->start();

	_timer_msg = new Timer();
	_timer_msg->start();

	_timeout_request = new Timer();

	_esp_enabled	= 0;
	_esp_running	= 0;

	_wifi_enabled	= 0;
	_wifi_connected	= 0;

	_mqtt_enabled	= 0;
	_mqtt_connected	= 0;

	_http_enabled	= 0;
	_http_running	= 0;

	_msg_counter	= 0;

	// bez techto vlaken nepobezi init_ll
	ESP8266::_thread_communication->start(&ESP8266::thread_communication);
	ESP8266::_thread_logic->start(&ESP8266::thread_logic);

	return 0;

}

bool ESP8266::running(void){
	return 0;
}

// vraci zaporne cislo - chybovy kod
int ESP8266::make_request(const char *command, const char* arg, char* response, uint32_t timeout){

	Countdown countdown(timeout);

	int32_t rc = 0;

	WIFI_ERROR("esp: make_request: ready to send command %s\n", command);
	rc = send_command(command, arg);
	if(rc<0){
		WIFI_ERROR("esp: make_request: command %s not send\n", command);
		return rc;
	} else {
		WIFI_ERROR("esp: make_request: ready to read response to command %s\n", command);
		rc = read_response(command, response, countdown.left_ms());
		if(rc<0){
			WIFI_ERROR("esp: make_request: response to command %s wasn't received\n", command);
		} else {
			WIFI_ERROR("esp: make_request: received response = %s, len = %d\n", response, rc);
		}

		return rc;
	}

}

// vraci kladne cislo - delka commandu s argumentem
// zaporne cislo - chyba odeslani
int ESP8266::send_command(const char* command, const char* arg){

	char cmd_buffer[128];
	//Countdown countdown;
	uint32_t rc = 0;

	strcpy(cmd_buffer, command);

	// if there is an argument, append it to the command
	if(arg!=NULL){
		strcat(cmd_buffer, ":");
		strcat(cmd_buffer, arg);
	}

	WIFI_TRACE("esp: command: sending command %s\n", cmd_buffer);
	rc = write_ll(SOCKET_COMMAND, cmd_buffer, strlen(cmd_buffer));
	if(rc!=strlen(cmd_buffer)){
		WIFI_ERROR("esp: send_command: send error=%d\n", rc);
		return rc;
	} else {
		WIFI_TRACE("esp: send_command: sent OK\n");
		return rc;
	}

	return -1;

}

/*
 * MODULE COMMANDS
 */
#define WIFICOMMAND_ESP_STATE		(const char*)"ESP/STATE"
#define WIFICOMMAND_ESP_MAC			(const char*)"ESP/MAC"
#define WIFICOMMAND_ESP_FIRMWARE	(const char*)"ESP/FIRMWARE"
#define WIFICOMMAND_ESP_ESPID		(const char*)"ESP/ESPID"
#define WIFICOMMAND_ESP_FLASHID		(const char*)"ESP/FLASHID"
#define WIFICOMMAND_ESP_FLASHSIZE	(const char*)"ESP/FLASHSIZE"
#define WIFICOMMAND_ESP_FLASHSPEED	(const char*)"ESP/FLASHSPEED"
#define WIFICOMMAND_ESP_FULLID		(const char*)"ESP/FULLID"

/*
 * WIFI COMMANDS
 */
#define WIFICOMMAND_WIFI_CREDENTIALS_CHANGED	(const char*)"WIFI/CREDENTIALS_CHANGED"
#define WIFICOMMAND_WIFI_SSID					(const char*)"WIFI/SSID"
#define WIFICOMMAND_WIFI_PASS					(const char*)"WIFI/PASS"
#define WIFICOMMAND_WIFI_CONNECTION				(const char*)"WIFI/CONNECTION"
#define WIFICOMMAND_WIFI_IP						(const char*)"WIFI/IP"

/*
 * MQTT COMMANDS
 */
#define WIFICOMMAND_MQTT_HOSTNAME	(const char*)"MQTT/HOSTNAME"
#define WIFICOMMAND_MQTT_PORT		(const char*)"MQTT/PORT"
#define WIFICOMMAND_MQTT_SERVICE	(const char*)"MQTT/SERVICE"

/*
 * HTTP COMMANDS
 */
#define WIFICOMMAND_HTTP_PORT		(const char*)"HTTP/PORT"
#define WIFICOMMAND_HTTP_SERVICE	(const char*)"HTTP/SERVICE"

int ESP8266::connect(struct_wifi_credentials *credentials, int timeout){

	_credentials = credentials;

	uint32_t rc = 0;
	Countdown countdown(timeout);

	rc = connect_module(countdown.left_ms());
	if(rc){
		WIFI_ERROR("esp: connect: ESP module connect error=%d\n", rc);
		return rc;
	} else {
		WIFI_WARNING("esp: connect: ESP module successfuly connected and initialized\n");
	}

	rc = connect_wifi(countdown.left_ms());
	if(rc){
		WIFI_ERROR("esp: connect: ESP module wifi connect error=%d", rc);
		return rc;
	} else {
		WIFI_WARNING("esp: connect: ESP module successfuly connected to wifi\n");
	}

	return 0;
}

int ESP8266::connect_module(int timeout){

	int32_t rc = 0;
	Countdown countdown(timeout);
	Timer timer;

	char response[128];

	timer.start();

	/*
	 * STATE
	 */
	do{
		timer.reset();
		rc = make_request(WIFICOMMAND_ESP_STATE, NULL, response, 200);

		// nedostal jsem zadnou odpoved
		if(rc<0){
			WIFI_WARNING("esp: connect_module: cmd %s without response\n", WIFICOMMAND_ESP_STATE);
		}

		// vyprsel celkovy cas na pripojeni
		if(countdown.expired()){
			WIFI_DEBUG("esp: connect_module: time for cmd %s expired\n", WIFICOMMAND_ESP_STATE);
			return -1;
		}

	} while(strcmp(response, "RUNNING")!=0);

	WIFI_DEBUG("esp: connect_module: cmd %s OK, request took %d ms\n", WIFICOMMAND_ESP_STATE, timer.read_ms());

	/*
	 * MAC ADDR
	 */
	do{
		timer.reset();
		rc = make_request(WIFICOMMAND_ESP_MAC, NULL, response, 200);

		// nedostal jsem zadnou odpoved
		if(rc<0){
			WIFI_WARNING("esp: connect_module: cmd %s without response\n", WIFICOMMAND_ESP_MAC);
		}

		// vyprsel celkovy cas na pripojeni
		if(countdown.expired()){
			WIFI_DEBUG("esp: connect_module: time for cmd %s expired\n", WIFICOMMAND_ESP_MAC);
			return -2;
		}

	} while(rc<0);

	strcpy(_module.mac, response);

	WIFI_DEBUG("esp: connect_module: cmd %s OK, request took %d ms\n", WIFICOMMAND_ESP_MAC, timer.read_ms());

	/*
	 * FIRMWARE
	 */
	do{
		timer.reset();
		rc = make_request(WIFICOMMAND_ESP_MAC, NULL, response, 200);

		// nedostal jsem zadnou odpoved
		if(rc<0){
			WIFI_WARNING("esp: connect_module: cmd %s without response\n", WIFICOMMAND_ESP_MAC);
		}

		// vyprsel celkovy cas na pripojeni
		if(countdown.expired()){
			WIFI_DEBUG("esp: connect_module: time for cmd %s expired\n", WIFICOMMAND_ESP_MAC);
			return -2;
		}

	} while(rc<0);

	string ver;
	string subver;
	ver.assign(response);

	// rozparsuj firmware
	// todo: nahradit W za realny znak
	_module.firmware_name='W';
	get_subpart(ver, subver, 1, '.');
	_module.firmware_major = atoi(subver.c_str());
	get_subpart(ver, subver, 2, '.');
	_module.firmware_minor = atoi(subver.c_str());
	get_subpart(ver, subver, 3, '.');
	_module.firmware_patch = atoi(subver.c_str());

	WIFI_DEBUG("esp: connect_module: cmd %s OK, request took %d ms\n", WIFICOMMAND_ESP_MAC, timer.read_ms());

	/*
	 * ESP ID
	 */
	do{
		timer.reset();
		rc = make_request(WIFICOMMAND_ESP_ESPID, NULL, response, 200);

		// nedostal jsem zadnou odpoved
		if(rc<0){
			WIFI_WARNING("esp: connect_module: cmd %s without response\n", WIFICOMMAND_ESP_ESPID);
		}

		// vyprsel celkovy cas na pripojeni
		if(countdown.expired()){
			WIFI_DEBUG("esp: connect_module: time for cmd %s expired\n", WIFICOMMAND_ESP_ESPID);
			return -2;
		}

	} while(rc<0);

	_module.espid = atoi(response);

	WIFI_DEBUG("esp: connect_module: cmd %s OK, request took %d ms\n", WIFICOMMAND_ESP_ESPID, timer.read_ms());

	/*
	 * FLASH ID
	 */
	do{
		timer.reset();
		rc = make_request(WIFICOMMAND_ESP_FLASHID, NULL, response, 200);

		// nedostal jsem zadnou odpoved
		if(rc<0){
			WIFI_WARNING("esp: connect_module: cmd %s without response\n", WIFICOMMAND_ESP_FLASHID);
		}

		// vyprsel celkovy cas na pripojeni
		if(countdown.expired()){
			WIFI_DEBUG("esp: connect_module: time for cmd %s expired\n", WIFICOMMAND_ESP_FLASHID);
			return -2;
		}

	} while(rc<0);

	_module.flashid = atoi(response);

	WIFI_DEBUG("esp: connect_module: cmd %s OK, request took %d ms\n", WIFICOMMAND_ESP_FLASHID, timer.read_ms());

	/*
	 * ESP FLASHSIZE
	 */
	do{
		timer.reset();
		rc = make_request(WIFICOMMAND_ESP_FLASHSIZE, NULL, response, 200);

		// nedostal jsem zadnou odpoved
		if(rc<0){
			WIFI_WARNING("esp: connect_module: cmd %s without response\n", WIFICOMMAND_ESP_FLASHSIZE);
		}

		// vyprsel celkovy cas na pripojeni
		if(countdown.expired()){
			WIFI_DEBUG("esp: connect_module: time for cmd %s expired\n", WIFICOMMAND_ESP_FLASHSIZE);
			return -2;
		}

	} while(rc<0);

	_module.flashsize = atoi(response);

	WIFI_DEBUG("esp: connect_module: cmd %s OK, request took %d ms\n", WIFICOMMAND_ESP_FLASHSIZE, timer.read_ms());

	/*
	 * ESP FLASHSPEED
	 */
	do{
		timer.reset();
		rc = make_request(WIFICOMMAND_ESP_FLASHSPEED, NULL, response, 200);

		// nedostal jsem zadnou odpoved
		if(rc<0){
			WIFI_WARNING("esp: connect_module: cmd %s without response\n", WIFICOMMAND_ESP_FLASHSPEED);
		}

		// vyprsel celkovy cas na pripojeni
		if(countdown.expired()){
			WIFI_DEBUG("esp: connect_module: time for cmd %s expired\n", WIFICOMMAND_ESP_FLASHSPEED);
			return -2;
		}

	} while(rc<0);

	_module.flashspeed = atoi(response);

	WIFI_DEBUG("esp: connect_module: cmd %s OK, request took %d ms\n", WIFICOMMAND_ESP_FLASHSPEED, timer.read_ms());

	/*
	 * ESP FULLID
	 */
	do{
		timer.reset();
		rc = make_request(WIFICOMMAND_ESP_FULLID, _fullid, response, 200);

		// nedostal jsem zadnou odpoved
		if(rc<0){
			WIFI_WARNING("esp: connect_module: cmd %s without response\n", WIFICOMMAND_ESP_FULLID);
		}

		// vyprsel celkovy cas na pripojeni
		if(countdown.expired()){
			WIFI_DEBUG("esp: connect_module: time for cmd %s expired\n", WIFICOMMAND_ESP_FULLID);
			return -2;
		}

	} while(!strcmp(response, _fullid)==0);

	WIFI_DEBUG("esp: connect_module: cmd %s OK, request took %d ms\n", WIFICOMMAND_ESP_FULLID, timer.read_ms());

	_esp_enabled = 1;
	_esp_running = 1;

	return 0;

}

int ESP8266::connect_wifi(int timeout){

	int32_t rc = 0;
	Countdown countdown(timeout);
	Timer timer;

	char response[128];

	timer.start();

	/*
	 * CREDENTIALS CHANGED
	 */
	do{
		timer.reset();
		rc = make_request(WIFICOMMAND_WIFI_CREDENTIALS_CHANGED, NULL, response, 200);

		// nedostal jsem zadnou odpoved
		if(rc<0){
			WIFI_WARNING("esp: connect_wifi: cmd %s without response\n", WIFICOMMAND_WIFI_CREDENTIALS_CHANGED);
		}

		// vyprsel celkovy cas na pripojeni
		if(countdown.expired()){
			WIFI_DEBUG("esp: connect_wifi: time for cmd %s expired\n", WIFICOMMAND_WIFI_CREDENTIALS_CHANGED);
			return -2;
		}

	} while(rc<0);

	if(strcmp(response, "TRUE")==0){
		_credentials_changed = true;
	} else {
		_credentials_changed = false;
	}

	WIFI_DEBUG("esp: connect_wifi: cmd %s OK, request took %d ms\n", WIFICOMMAND_WIFI_CREDENTIALS_CHANGED, timer.read_ms());

	/*
	 *
	 *
	 *
	 * TODO: GET/SET WIFI CREDENTIALS
	 *
	 *
	 *
	 *
	 */


	if(_credentials_changed){

		/*
		 * CREDENTIALS CHANGED RESET
		 */
		do{
			timer.reset();
			rc = make_request(WIFICOMMAND_WIFI_CREDENTIALS_CHANGED, "FALSE", response, 200);

			// nedostal jsem zadnou odpoved
			if(rc<0){
				WIFI_WARNING("esp: connect_wifi: cmd %s without response\n", WIFICOMMAND_WIFI_CREDENTIALS_CHANGED);
			}

			// vyprsel celkovy cas na pripojeni
			if(countdown.expired()){
				WIFI_DEBUG("esp: connect_wifi: time for cmd %s expired\n", WIFICOMMAND_WIFI_CREDENTIALS_CHANGED);
				return -2;
			}

		} while(strcmp(response, "FALSE")!=0);

		WIFI_DEBUG("esp: connect_wifi: cmd %s OK, request took %d ms\n", WIFICOMMAND_WIFI_CREDENTIALS_CHANGED, timer.read_ms());
	}

	/*
	 * WIFI CONNECT
	 */
	do{
		timer.reset();
		rc = make_request(WIFICOMMAND_WIFI_CONNECTION, "CONNECT", response, 200);

		// nedostal jsem zadnou odpoved
		if(rc<0){
			WIFI_WARNING("esp: connect_wifi: cmd %s without response\n", WIFICOMMAND_WIFI_CONNECTION);
		}

		// vyprsel celkovy cas na pripojeni
		if(countdown.expired()){
			WIFI_DEBUG("esp: connect_wifi: time for cmd %s expired\n", WIFICOMMAND_WIFI_CONNECTION);
			return -2;
		}

	} while(rc<0);

	if(strcmp(response, "CONNECTED")==0){
		_wifi_connected = true;
	}

	WIFI_DEBUG("esp: connect_wifi: cmd %s OK, request took %d ms\n", WIFICOMMAND_WIFI_CONNECTION, timer.read_ms());

	Thread::wait(1000);

	/*
	 * WIFI GET IP
	 */
	do{
		timer.reset();
		rc = make_request(WIFICOMMAND_WIFI_IP, NULL, response, 200);

		// nedostal jsem zadnou odpoved
		if(rc<0){
			WIFI_WARNING("esp: connect_wifi: cmd %s without response\n", WIFICOMMAND_WIFI_IP);
		}

		// vyprsel celkovy cas na pripojeni
		if(countdown.expired()){
			WIFI_DEBUG("esp: connect_wifi: time for cmd %s expired\n", WIFICOMMAND_WIFI_IP);
			return -2;
		}

	} while(rc<0);

	strcpy(_ip, response);

	WIFI_DEBUG("esp: connect_wifi: cmd %s OK, request took %d ms\n", WIFICOMMAND_WIFI_IP, timer.read_ms());

	_wifi_enabled = 1;

	Thread::wait(1000);

	return 0;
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

		int32_t rc = 0;
		Countdown countdown(timeout);
		Timer timer;

		char response[128];

		timer.start();

		/*
		 * SET MQTT HOSTNAME
		 */
		do{
			timer.reset();
			rc = make_request(WIFICOMMAND_MQTT_HOSTNAME, _mqtt_hostname, response, 200);

			// nedostal jsem zadnou odpoved
			if(rc<0){
				WIFI_WARNING("esp: connect_mqtt: cmd %s without response\n", WIFICOMMAND_MQTT_HOSTNAME);
			}

			// vyprsel celkovy cas na pripojeni
			if(countdown.expired()){
				WIFI_DEBUG("esp: connect_mqtt: time for cmd %s expired\n", WIFICOMMAND_MQTT_HOSTNAME);
				return -2;
			}

		} while(strcmp(response, _mqtt_hostname)!=0);

		WIFI_DEBUG("esp: connect_mqtt: cmd %s OK, request took %d ms\n", WIFICOMMAND_MQTT_HOSTNAME, timer.read_ms());

		/*
		 * SET MQTT PORT
		 */
		char port_buff[16];
		sprintf(port_buff, "%u", (unsigned int)_mqtt_port);

		do{
			timer.reset();
			rc = make_request(WIFICOMMAND_MQTT_PORT, port_buff, response, 200);

			// nedostal jsem zadnou odpoved
			if(rc<0){
				WIFI_WARNING("esp: connect_mqtt: cmd %s without response\n", WIFICOMMAND_MQTT_PORT);
			}

			// vyprsel celkovy cas na pripojeni
			if(countdown.expired()){
				WIFI_DEBUG("esp: connect_mqtt: time for cmd %s expired\n", WIFICOMMAND_MQTT_PORT);
				return -2;
			}

		} while(strcmp(response, port_buff)!=0);

		WIFI_DEBUG("esp: connect_mqtt: cmd %s OK, request took %d ms\n", WIFICOMMAND_MQTT_PORT, timer.read_ms());

		/*
		 * MQTT START
		 */
		do{
			timer.reset();
			rc = make_request(WIFICOMMAND_MQTT_SERVICE, "CONNECT", response, 200);

			// nedostal jsem zadnou odpoved
			if(rc<0){
				WIFI_WARNING("esp: connect_mqtt: cmd %s without response\n", WIFICOMMAND_MQTT_SERVICE);
			}

			// vyprsel celkovy cas na pripojeni
			if(countdown.expired()){
				WIFI_DEBUG("esp: connect_module: time for cmd %s expired\n", WIFICOMMAND_MQTT_SERVICE);
				return -2;
			}

		} while(strcmp(response, "CONNECTED")!=0);

		_mqtt_connected = 1;

		WIFI_DEBUG("esp: connect_mqtt: cmd %s OK, request took %d ms\n", WIFICOMMAND_MQTT_SERVICE, timer.read_ms());

		_mqtt_enabled = 1;

		return 0;
	}

	return -5;
}

int ESP8266::start_http(int port, int timeout){

	_http_port		= port;

	// wifi cip jeste nenabehl
	if(_esp_running == 0) {
		WIFI_DEBUG("esp: start_http: ESP cip jeste nebezi, zadost o pripojeni k MQTT zamitnuta\n");
		return -1;
	}

	if(_http_running){

		WIFI_INFO("esp: connect_mqtt: HTTP bezi z DRIVEJSKA\n");
		return 0;

	} else {

		int32_t rc = 0;
		Countdown countdown(timeout);
		Timer timer;

		char response[128];

		timer.start();

		/*
		 * SET HTTP PORT
		 */
		char port_buff[16];
		sprintf(port_buff, "%u", (unsigned int)_http_port);

		do{
			timer.reset();
			rc = make_request(WIFICOMMAND_HTTP_PORT, port_buff, response, 500);

			// nedostal jsem zadnou odpoved
			if(rc<0){
				WIFI_WARNING("esp: start_http: cmd %s without response\n", WIFICOMMAND_HTTP_PORT);
			}

			/*
			if(rc>0){
				WIFI_DEBUG(">>>>>>>esp: start_http: %s=%s\n", WIFICOMMAND_HTTP_PORT, response);
			}
			*/

			// vyprsel celkovy cas na pripojeni
			if(countdown.expired()){
				WIFI_DEBUG("esp: start_http: time for cmd %s expired\n", WIFICOMMAND_HTTP_PORT);
				return -2;
			}

		} while(strcmp(response, port_buff)!=0);

		WIFI_DEBUG("esp: start_http: cmd %s OK, request took %d ms\n", WIFICOMMAND_HTTP_PORT, timer.read_ms());

		/*
		 * HTTP START
		 */
		do{
			timer.reset();
			rc = make_request(WIFICOMMAND_HTTP_SERVICE, "START", response, 200);

			// nedostal jsem zadnou odpoved
			if(rc<0){
				WIFI_WARNING("esp: connect_wifi: cmd %s without response\n", WIFICOMMAND_HTTP_SERVICE);
			}

			// vyprsel celkovy cas na pripojeni
			if(countdown.expired()){
				WIFI_DEBUG("esp: connect_wifi: time for cmd %s expired\n", WIFICOMMAND_HTTP_SERVICE);
				return -2;
			}

		} while(strcmp(response, "RUNNING")!=0);

		_http_running = 1;

		WIFI_DEBUG("esp: start_http: cmd %s OK, request took %d ms\n", WIFICOMMAND_HTTP_SERVICE, timer.read_ms());

		_http_enabled = 1;

		return 0;

	}

	return -3;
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

// vraci kladne cislo - delka argumentu odpovědi
// zaporne cislo - chyba
uint32_t ESP8266::read_response(const char* command, char* response, uint32_t timeout){

	Countdown countdown(timeout);

	uint32_t i = 0;
	std::size_t found;
	uint32_t rc = 0;

	// waiting for response
	do{

		// try to lock incomming list
		if(mutex_incomming_esp.trylock()){

			if(_wifi_incomming->size()){

				WIFI_TRACE("esp: read_response: prichozi buffer ma %d zprav\n", _wifi_incomming->size());

				// prohleda zpravy
				for(i=0; i<_wifi_incomming->size(); i++){

					// looking only for command sockets
					if(_wifi_incomming->at(i).socket != SOCKET_COMMAND){
						switch(_wifi_incomming->at(i).socket){
						case SOCKET_ACK:
							WIFI_TRACE("esp: read_response: ignoruju prichozi ack socket\n");
							break;
						case SOCKET_HTTP:
							WIFI_TRACE("esp: read_response: ignoruju prichozi http socket\n");
							break;
						case SOCKET_MQTT:
							WIFI_TRACE("esp: read_response: ignoruju prichozi mqtt socket\n");
							break;
						default:
							WIFI_TRACE("esp: read_response: ignoruju prichozi neznamy socket\n");
						}
						continue;
					}

					// found response
					found = _wifi_incomming->at(i).data.find(command);
					if (found!=std::string::npos){
						WIFI_TRACE("esp: read_response: msg found\n");

						strcpy(response, _wifi_incomming->at(i).data.substr(found+strlen(command)+1).c_str());
						// todo: spadne to na binarnich datech
						rc = strlen(response);
						WIFI_TRACE("esp: read_response: response received in %d ms\n", countdown.left_ms());
						_wifi_incomming->erase(_wifi_incomming->begin() + i);

						//_wifi_incomming->clear();

						mutex_incomming_esp.unlock();
						return rc;
					}
				}

				WIFI_TRACE("esp: read_response: nejaka zprava prisla, ale chci jinou\n");

			} else {
				WIFI_TRACE("esp: read_response: zatim neprisla zadna zprava, cekam na nejakou\n");
			}

			// there is no response
			mutex_incomming_esp.unlock();

		} else {
			WIFI_ERROR("esp: response_ll: nepodaril se lock listu\n");
		}

		Thread::wait(1);

	} while(!countdown.expired());

	WIFI_ERROR("esp: response_ll: odpoved neprisla\n");

	// response wasn't received in given time
	return -1;
}

/*
 * TODO: dokumentace
 */
void ESP8266::thread_logic() {

	uint32_t i;

	char cmd_buffer[128];

	_timeout_request->start();

	while(1){

		// tady poběží zpracovávací smyčka příchozích commandů z ESP

		/*
		// pokud neni wifi cip inicializovany, kazdou sekundu se mu
		// pokusi poslat dotaz na state
		if((_esp_enabled == 1) && (_esp_running == 0)){

			// tady by mela byt cela connect procedura znova
			WIFI_WARNING("esp: logic: ESP se odpojilo, pokusim se ho znova automaticky nahodit\n");

		} else if((_mqtt_enabled == 1) && (_mqtt_connected == 0)){

			WIFI_WARNING("esp: logic: MQTT se odpojilo, pokusim se ho znova automaticky nahodit\n");

		} else if((_http_enabled == 1) && (_http_running == 0)){

			WIFI_WARNING("esp: logic: HTTP se odpojilo, pokusim se ho znova automaticky nahodit\n");

		}
		*/

        Thread::wait(1);

	}
}

/*
 * TODO: dokumentace
 */
void ESP8266::thread_communication() {

	// do teto promenne si skladam kousky dat, co mi chodi ze seriovky
	// TODO: to by melo byt v budoucnu predelane tak, aby se to nepocitalo do stacku
	string	rx_msg;
	rx_msg.reserve(1024);

	uint32_t ack_num = 0;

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
		//WIFI_WARNING(".");
		osEvent evt = Thread::signal_wait(0, 1);

		// přišel signál, to znamená, že je buffer plný
		if(evt.value.signals & 0x01){

			//testpin = 0;
			NVIC_DisableIRQ(USART6_IRQn);
			//WIFI_WARNING("SIG\n");

			// pri prichozim kousku dat si ho nekam ulozim a resetuju bezici timer
			rx_msg.append(buffer_rx_ptr, buffer_rx_cnt[!buffer_rx_selector]);
			NVIC_EnableIRQ(USART6_IRQn);

			_timer_rx->reset();

		// signál nepřišel, podivam se aspon tak na buffer
		} else {

			// neco v bufferu je
			if(buffer_rx_cnt[buffer_rx_selector]){

				// todo: nicemu nepomohlo disable IRQ
				// ale nicemu to asi neuskodi
				NVIC_DisableIRQ(USART6_IRQn);

				//WIFI_WARNING("DATA");

				// - aktualizuju pointer na data
				buffer_rx_ptr = buffer_rx[buffer_rx_selector];
				// prepnu prijem na druhy buffer
				buffer_rx_selector=!buffer_rx_selector;
				// vynuluju novy prepnuty counter
				buffer_rx_cnt[buffer_rx_selector] = 0x00;
				NVIC_EnableIRQ(USART6_IRQn);

				// pri prichozim kousku dat si ho nekam ulozim a resetuju bezici timer
				rx_msg.append(buffer_rx_ptr, buffer_rx_cnt[!buffer_rx_selector]);
				_timer_rx->reset();

			}
		}

		/*
		if(rx_msg.size()){
			WIFI_WARNING("esp: communication: rx_msg SIZE = %d!!!\n", rx_msg.size());
			//Thread::wait(10);
		}
		*/

		if(mutex_incomming_esp.lock(10)==osOK){

			//WIFI_WARNING("ESP: communication: mutex se zamknul\n");

			// par ms uz neprisly zadne data a zaroven jich mam par nabufferovanych
			if((_timer_rx->read_ms()>ESP_MESSAGE_TIME_DIFF) && (rx_msg.size())){

				WIFI_TRACE("ESP: communication: budu zapisovat do bufferu %d znaku\n", rx_msg.size());

				// zahazuje kratke zpravy
				if(rx_msg.size()<=8) {
					WIFI_ERROR("ESP: communication: zahozena kratka prichozi zprava (len=%d)\n", rx_msg.size());

				// uklada dlouhe zpravy
				} else {

					// parsuje zname zpravy
					if((rx_msg.at(0)=='M') || (rx_msg.at(0)=='H') || (rx_msg.at(0)=='C') || (rx_msg.at(0)=='A')){

						WIFI_TRACE("esp: communication: prichozi data z ESP, delka = %d, socket = %c\n", rx_msg.size(), rx_msg.at(0));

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
								uint32_t rc = 0;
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

								ack_num = atoi(message.data.c_str());

								WIFI_TRACE("esp: communication: prisel mi ack na zpravu %d\n", ack_num);

								// pridam prichozi ACK do fronty acknowledgi, pak si to vyzvednu jinde
								queue_ack.put(&ack_num);
								// todo: checkovat navratovou hodnotu
							}
						}
					}
				}

				WIFI_TRACE("esp: communication: budu cleanovat zpravu a resetovat timer\n");

				_timer_rx->reset();
				rx_msg.clear();

				WIFI_TRACE("esp: communication: zapsano do bufferu\n");

			// konec timeru a overovani velikosti
			} else {
				//WIFI_WARNING("esp: communication: neni velikost nebo timer\n");
			}

			mutex_incomming_esp.unlock();

		} else {

			WIFI_ERROR("esp: communication: nepodarilo se locknout mutex a ve zprave neco zbylo\n");

/*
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

bool ESP8266::serialize_packet(){

}

bool ESP8266::deserialize_packet(){

}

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
		WIFI_WARNING("ESP: read: cip jeste nebezi, odmitam jakekoliv cteni zvenci\n");
		Thread::wait(10);
		return -1;
	}

	if((socket==SOCKET_MQTT) && (_mqtt_connected==0)){
		WIFI_WARNING("ESP: mqtt jeste neni ready, odmitam MQTT cteni\n");
		Thread::wait(10);
		return -2;
	}

	if((socket==SOCKET_HTTP) && (_http_running==0)){
		WIFI_WARNING("ESP: http jeste neni ready, odmitam HTTP cteni\n");
		Thread::wait(10);
		return -3;
	}

	//testpin = 1;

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
					//testpin = 0;

					mutex_incomming_esp.unlock();

					return data.size();
				}
			}
		}

		mutex_incomming_esp.unlock();

	} else {
		//WIFI_ERROR("esp: read: zamknuto\n");
	}

	//testpin = 0;

	// prichozi buffer je prazdny
	return 0;
}

//  Number of received bytes on success, negative error code on failure
int ESP8266::read(socket_t socket, char* buffer, int len){

	if(_esp_running == 0){
		WIFI_DEBUG("esp: read: cip jeste nebezi, odmitam jakekoliv cteni\n");
		return -1;
	}

	if((socket==SOCKET_MQTT) && (_mqtt_connected==0)){
		WIFI_DEBUG("ESP: read: mqtt jeste neni ready, odmitam MQTT cteni\n");
		return -2;
	}

	if((socket==SOCKET_HTTP) && (_http_running==0)){
		WIFI_DEBUG("ESP: read: http jeste neni ready, odmitam HTTP cteni\n");
		return -3;
	}

	if(mutex_incomming_esp.lock(10)==osOK){

		uint32_t i = 0;

		//WIFI_DEBUG("esp: zkousim cist packet\n");
		//Thread::wait(1);

		//testpin = 1;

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

					WIFI_DEBUG("esp: read: precetl jsem %d znaku\n", skutecnadelka);

					//testpin = 0;

					// vratim skutecnou platnou delku dat, co jsem cetl
					mutex_incomming_esp.unlock();

					return skutecnadelka;

				}
			}
		}

		mutex_incomming_esp.unlock();

	} else {
		WIFI_ERROR("esp: read: zamknuto\n");
	}

	//testpin = 0;

	return 0;
}


/*
 * TODO: dokumentace
 * TODO: návratová hodnota
 */
// Number of sent bytes on success, negative error code on failure
int ESP8266::write(socket_t socket, string data){

	if(_esp_running == 0){
		WIFI_DEBUG("esp: write: cip jeste nebezi, odmitam jakykoliv zapis\n");
		return -1;
	}

	if((socket==SOCKET_MQTT) && (_mqtt_connected==0)){
		WIFI_DEBUG("esp: write: mqtt jeste neni ready, odmitam MQTT zapis\n");
		return -2;
	}

	if((socket==SOCKET_HTTP) && (_http_running==0)){
		WIFI_DEBUG("esp: write: http jeste neni ready, odmitam HTTP zapis\n");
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
		WIFI_TRACE("esp: write: cip jeste nebezi, odmitam jakykoliv zapis\n");
		return -1;
	}

	if((socket==SOCKET_MQTT) && (_mqtt_connected==0)){
		WIFI_TRACE("esp: write: mqtt jeste neni ready, odmitam MQTT zapis\n");
		return -2;
	}

	if((socket==SOCKET_HTTP) && (_http_running==0)){
		WIFI_TRACE("esp: write: http jeste neni ready, odmitam HTTP zapis\n");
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
int ESP8266::write_ll(socket_t socket, char* buffer, uint32_t len){

	if(mutex_outcomming_esp.lock(10)==osOK){

		// pokud od odeslani posledni zpravy uplynulo mene nez ESP_OUTCOMMING_MSG_DELAY,
		// tak si cekaci rutina dopocita cekani prave na ESP_OUTCOMMING_MSG_DELAY
		if(_timer_msg->read_ms()<ESP_OUTCOMMING_MSG_DELAY){
			WIFI_TRACE("ESP: write_ll: cekam jeste %d ms\n", ESP_OUTCOMMING_MSG_DELAY-_timer_msg->read_ms());
			Thread::wait(ESP_OUTCOMMING_MSG_DELAY-_timer_msg->read_ms());
		} else {
			WIFI_TRACE("ESP: write_ll: necekam\n");
		}

		uint32_t i = 0;

		// timeout na low level odeslani by se mel generovat podle delky dat
		Countdown countdown(1000);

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

		Timer timer_ack;
		// pustim timer, ktery meri, jak rychle prisla odpoved
		timer_ack.start();

		do{

			while(!wifi.writeable()){
				WIFI_ERROR("esp: write_ll: neni ready na odeslani\n");
			}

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
				WIFI_TRACE("esp: write_ll: odeslal jsem ACK na zpravu %s a vracim %d\n", buffer, len);
				mutex_outcomming_esp.unlock();
				return len;

			// poslal jsem nejake data a jeste budu cekat na jejich potvrzeni
			} else {

				timer_ack.reset();

				WIFI_DEBUG("esp: write_ll: poslal jsem data s cislem %d, remaining timeout = %d\n", _msg_counter, countdown.left_ms());

				// u dat čekám 100ms na odpověď
				// todo: udělat čekani variabilni podle delky dat
				osEvent evt = queue_ack.get(ESP_ACKNOWLEDGE_TIMEOUT);

				// prišel ACK
				if (evt.status == osEventMessage) {
					WIFI_DEBUG("esp: write_ll: some ack received\n");
					uint32_t num = 0;
					// TODO: jde to i bez memcpy
					memcpy(&num, evt.value.p, 4);

					//num = (uint32_t)&evt.value.v;

					// prislo potvrzeni stejne zpravy
					if(num == _msg_counter){

						WIFI_DEBUG("esp: write_ll: zprava %d byla potvrzena za %u ms, remainign timeout = %d\n", _msg_counter, timer_ack.read_ms(), countdown.left_ms());

						_msg_counter++;

						WIFI_TRACE("ESP: write_ll: budu odemykat\n");
						// odesilana zprava byla protistranou potvrzena
						// odemykam mutex a vracim pocet odeslanych dat
						mutex_outcomming_esp.unlock();
						WIFI_TRACE("ESP: write_ll: probehlo, vracim %d, remaining countdown = %d\n", len, countdown.left_ms());
						return len;

					// přišlo potvrzení jiné zprávy
					// cyklus se otoci posle zpravu znova, pokud ma cas
					} else {

						WIFI_WARNING(">>> esp: write_ll: zprava %d NEbyla potvrzena za %u ms (misto ni %u), remaining countdown = %d\n", _msg_counter, timer_ack.read_ms(), num, countdown.left_ms());
					}

				// neprisel ACK v dobe kdy mel
				// cyklus se otoci posle zpravu znova, pokud ma cas
				} else {
					WIFI_WARNING("esp: write_ll: zprava acknowledge %d timeout, remaining countdown = %d\n", _msg_counter, countdown.left_ms());
				}
			}

			// vypocitam si, jak dlouho zatim plni funkce pozadavek
			//totaltime+=_timer_ack.read_ms();

			// vyresetuje lokalni timer, co meri, za jak dlouho od zacatku vysilani prisel ACK
			//timer_ack.reset();

		} while(!countdown.expired());

		mutex_outcomming_esp.unlock();

		WIFI_ERROR("ESP: write_ll: countdown expired\n");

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
