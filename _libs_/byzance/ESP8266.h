#if defined(TARGET_BYZANCE_YODAG2)

#ifndef ESP8266_H
#define ESP8266_H

#include "mbed.h"

#include "Byzance_YODAG2.h"
#include "ByzanceLogger.h"
#include "extmem_config.h"
#include "byzance_config.h"

/*
 * TODO předělat
 */
typedef enum
{
	SOCKET_UNKNOWN	= (char)0x00,
	SOCKET_COMMAND	= (char)'C',
	SOCKET_HTML		= (char)'H',
	SOCKET_MQTT 	= (char)'M'
} socket_t;

struct wifimsg_struct {
	socket_t socket;
	uint8_t crc;
	string data;
};

class ESP8266{

public:

	static void	init(int baud=115200);

	static void run();
	static void stop();

	// pokud je neco doruceneho k precteni, vrati true, jinak false
	static bool readable();

	/*
	 * Cteci funkce
	 */
	static int read(socket_t socket, string& data);
	static int read(socket_t socket, unsigned char* buffer, int len);

	/*
	 * Zapisovaci funkce
	 */
	static int write(socket_t socket, string data);
	static int write(socket_t socket, unsigned char* buffer, int len);

	static char command(char* buffer, uint32_t len);

	static uint32_t get_stack_size(void);
	static uint32_t get_free_stack(void);
	static uint32_t get_used_stack(void);
	static uint32_t get_max_stack(void);
   
protected:

	/*
	 * Thread pointers
	 */
	static Thread	*_thread_communication;

	static Timer *_timer;

	/*
	 * Thread functions
	 */
	static void thread_communication();

	static void wifi_received_char();

	static list<wifimsg_struct>	*_wifi_outcomming;
	static list<wifimsg_struct>	*_wifi_incomming;

private:
    
    ESP8266() {};
    ~ESP8266() {};
};

#endif /* ESP8266_H */

#endif /* defined(TARGET_BYZANCE_YODAG2) */
