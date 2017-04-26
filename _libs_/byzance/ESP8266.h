#if defined(TARGET_BYZANCE_YODAG2) || \
    defined (TARGET_BYZANCE_YODAG3E)

#ifndef ESP8266_H
#define ESP8266_H

#include "mbed.h"
#include "byzance_debug.h"
#include "extmem_config.h"
#include "byzance_config.h"
#include <deque>
#include "struct_mqtt.h"
#include "struct_wifi_module.h"
#include "struct_wifi_credentials.h"
#include "support_functions.h"

// there is Countdown implementation
// TODO: do something with it HW-354
#include "Countdown.h"

#ifndef WIFI_DEBUGGING_LEVEL
#define WIFI_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if WIFI_DEBUGGING
	#if WIFI_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define WIFI_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define WIFI_LOG(...);		{}
	#endif

	#if WIFI_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define WIFI_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define WIFI_ERROR(...);		{}
	#endif

	#if WIFI_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define WIFI_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define WIFI_WARNING(...);	{}
	#endif

	#if WIFI_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define WIFI_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define WIFI_INFO(...);	{}
	#endif

	#if WIFI_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define WIFI_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define WIFI_DEBUG(...);		{}
	#endif

	#if WIFI_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define WIFI_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define WIFI_TRACE(...);		{}
	#endif

#else
	#define WIFI_LOG(...);		{}
	#define WIFI_ERROR(...);		{}
	#define WIFI_WARNING(...);	{}
	#define WIFI_INFO(...);		{}
	#define WIFI_DEBUG(...);		{}
	#define WIFI_TRACE(...);		{}
#endif

typedef enum
{
	SOCKET_UNKNOWN	= (char)0x00,
	SOCKET_COMMAND	= (char)'C',
	SOCKET_HTTP		= (char)'H',
	SOCKET_MQTT 	= (char)'M',
	SOCKET_ACK		= (char)'A'
} socket_t;

// s tímhle se pracuje na vyšší úrovni
struct wifimsg_struct {
	socket_t	socket;
	string		data;
	uint32_t	req_id;
};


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

struct wifimsg_struct_ll{
	socket_t	socket;
	uint16_t	crc;
	uint16_t	size;
	uint16_t	msgcnt;
	uint32_t	req_id;
	string		data;
};

class ESP8266{

public:

	/*
	 * Inicializace čipu
	 */
	static int	init(char* full_id, int baud = 921600);

	static int connect_module(int timeout);
	static int connect_wifi(int timeout);

	static int	connect(struct_wifi_credentials *credentials, int timeout = 10000);

	/*
	 * Kontrola, jestli je cip spravne zinicializovan a bezi
	 */
	static bool running(void);

	/*
	 *	Puštění MQTT nebo HTTP služby na čipu
	 */
	static int connect_mqtt(char* hostname, int port, int timeout);
	static int start_http(int port, int timeout);

	/*
	 * Informace o čipu
	 */
	static bool get_module_info(struct_wifi_module *module);

	static const char* get_ip_address();

	/*
	 * Start/stop komunikačních vláken
	 */
	//static void run();
	static void stop();

	/*
	 *
	 */
	static bool wifi_connected();
	static bool mqtt_connected();
	static bool http_running();

	// pokud je neco doruceneho k precteni (v libovolnem socketu), vrati true, jinak false
	static bool readable();
	// pokud je neco doruceneho k precteni (v konkretnim socketu), vrati true, jinak false
	static bool readable(socket_t socket);

	// vrati celkovy pocet VSECH prijatych nezpracovanych zprav v bufferu
	static int pending();
	// vrati celkovy pocet prijatych nezpracovanych zprav v bufferu v konkretnim socketu
	static int pending(socket_t socket);

	/*
	 * Read/Write
	 */
	static int read(socket_t socket, char* buffer, int len);
	static int write(socket_t socket, const char* buffer, int len);

	/*
	 * Stack functions
	 */
	static uint32_t get_stack_size_communication(void);
	static uint32_t get_free_stack_communication(void);
	static uint32_t get_used_stack_communication(void);
	static uint32_t get_max_stack_communication(void);
	static Thread::State get_state_communication(void);
	static osPriority get_priority_communication(void);

	static uint32_t get_stack_size_logic(void);
	static uint32_t get_free_stack_logic(void);
	static uint32_t get_used_stack_logic(void);
	static uint32_t get_max_stack_logic(void);
	static Thread::State get_state_logic(void);
	static osPriority get_priority_logic(void);
   
protected:

	static int		send_command(const char* command, const char* arg);
	static uint32_t	read_response(const char* command, char* response, uint32_t timeout = 10);
	static int		make_request(const char *command, const char* arg, char* response, uint32_t timeout);

	static bool		serialize_packet(wifimsg_struct *data_user, wifimsg_struct_ll *data_ll);
	static bool		deserialize_packet(wifimsg_struct_ll *data_ll, wifimsg_struct *data_user);

	static int		write_ll(socket_t socket, char* buffer, uint32_t len);
	static char		command_read(char* buffer, uint32_t len, uint32_t timeout);

	/*
	 * Thread pointers
	 */
	static Thread	*_thread_communication;
	static Thread	*_thread_logic;

	/*
	 * Timer, se kterym se meri timeout jednotlivych znaku po seriovce
	 */
	static Timer *_timer_rx;

	/*
	 * Timer, se kterym se meri rozestup naposledy odeslanych zprav
	 */
	static Timer *_timer_msg;

	/*
	 * Timer, se kterym se meri timeout odeslanych requestu
	 */
	static Timer *_timeout_request;

	/*
	 * Pomoci FULL_ID Yody se hlasi WIFI do OTA a jako hotspot
	 */
	static char *_fullid;
	//static bool  _fullid_valid;

	/*
	 * Kam se bude připojovat MQTT socket v ESP
	 */
	static char *_mqtt_hostname;
	//static bool  _mqtt_hostname_valid; // jestli je to skutecne nastaveno v ESP

	/*
	 * MQTT port
	 */
	static uint32_t	_mqtt_port;
	//static bool		_mqtt_port_valid; // jestli je to skutecne nastaveno v ESP

	/*
	 * pridelena IP adresa HTTP servereu
	 */
	static char *_ip;

	/*
	 * HTTP port
	 */
	static uint32_t	_http_port;
	static bool		_http_port_valid;

	static uint16_t _msg_counter;

	static struct_wifi_module		_module;
	//static struct_wifi_module_flags _module_flags;

	static struct_wifi_credentials	*_credentials;
	//static bool _ssid_valid;
	//static bool _pass_valid;

	/*
	 * Thread functions
	 */
	// toto vlakno zajistuje wifi komunikaci
	static void thread_communication();

	// toto vlakno zajistuje wifi logiku
	static void thread_logic();

	static void wifi_received_char();

	static deque<wifimsg_struct>	*_wifi_outcomming;
	static deque<wifimsg_struct>	*_wifi_incomming;

	// zapnul jsem ESP
	static bool _esp_enabled;

	// ESP skutecne bezi
	static bool _esp_running;

	// zapnul jsem pripojeni k wifine
	static bool _wifi_enabled;

	// ESP je pripojeno k wifine
	static bool _wifi_connected;

	static bool _credentials_changed;
	static bool _credentials_changed_valid;

	// zapnul jsem MQTT
	static bool _mqtt_enabled;

	// MQTT socket uvnitr ESP je napojen na MQTT broker (skutecny stav)
	static bool _mqtt_connected;

	// zapnul jsem http
	static bool _http_enabled;

	// na ESP bezi nebo nebezi HTTP server
	static bool _http_running;

private:
    
    ESP8266() {};
    ~ESP8266() {};
};

#endif /* ESP8266_H */

#endif /* TARGETS DEFINED */
