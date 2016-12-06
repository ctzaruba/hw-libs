#if defined(TARGET_BYZANCE_YODAG2)

#ifndef ESP8266_H
#define ESP8266_H

#include "mbed.h"

#include "Byzance_YODAG2.h"
#include "ByzanceLogger.h"
#include "extmem_config.h"
#include "byzance_config.h"
#include <deque>

// todo: vyhodit nekam do definici
#define DEBUG_ESP8266 0

typedef enum
{
	SOCKET_UNKNOWN	= (char)0x00,
	SOCKET_COMMAND	= (char)'C',
	SOCKET_HTTP		= (char)'H',
	SOCKET_MQTT 	= (char)'M',
	SOCKET_ACK		= (char)'A'
} socket_t;

struct wifimsg_struct {
	socket_t socket;
	string data;
};

class ESP8266{

public:

	static void	init(char* full_id, int baud=115200);
	static int connect_mqtt(char* hostname, int port, int timeout);

	static char* get_mac(void);
	static char* get_firmware(void);

	static void run();
	static void stop();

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
	 * Cteci funkce
	 */
	static int read(socket_t socket, string& data);
	static int read(socket_t socket, char* buffer, int len);

	/*
	 * Zapisovaci funkce
	 */
	static int write(socket_t socket, string data);
	static int write(socket_t socket, const char* buffer, int len);

	static uint32_t get_stack_size_communication(void);
	static uint32_t get_free_stack_communication(void);
	static uint32_t get_used_stack_communication(void);
	static uint32_t get_max_stack_communication(void);

	static uint32_t get_stack_size_logic(void);
	static uint32_t get_free_stack_logic(void);
	static uint32_t get_used_stack_logic(void);
	static uint32_t get_max_stack_logic(void);
   
protected:

	static int write_ll(socket_t socket, char* buffer, uint32_t len);
	static char command_read(char* buffer, uint32_t len, uint32_t timeout);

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
	static char *_full_id;

	/*
	 * Kam se bude připojovat MQTT socket v ESP
	 */
	static char *_mqtt_hostname;
	volatile static bool  _mqtt_hostname_valid; // jestli je to skutecne nastaveno v ESP

	/*
	 * MQTT port
	 */
	static uint32_t	_mqtt_port;
	static bool		_mqtt_port_valid; // jestli je to skutecne nastaveno v ESP

	/*
	 * pridelena IP adresa HTTP servereu
	 */
	static char *_http_ip;

	/*
	 * MAC adresa wifi
	 */
	static char	*_mac_address;

	/*
	 * Firmware verze wifi
	 */
	static char* _firmware;

	static uint16_t _msg_counter;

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

	// wifi bezi a je pripraveno na prikazy
	static bool _esp_running;

	// ESP je pripojeno k wifine
	static bool _wifi_connected;

	// zapnul jsem MQTT
	static bool _mqtt_enabled;

	// MQTT socket uvnitr ESP je napojen na MQTT broker (skutecny stav)
	static bool _mqtt_connected;

	// na ESP bezi nebo nebezi HTTP server
	static bool _http_running;

private:
    
    ESP8266() {};
    ~ESP8266() {};
};

#endif /* ESP8266_H */

#endif /* defined(TARGET_BYZANCE_YODAG2) */
