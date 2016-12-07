#if defined(TARGET_BYZANCE_YODAG2)

#ifndef YODAG2_HTTP_SERVER_H
#define YODAG2_HTTP_SERVER_H

#include "mbed.h"

#include "Byzance_YODAG2.h"
#include "ByzanceLogger.h"
#include "MQTTClient.h"
#include "extmem_config.h"
#include "byzance_config.h"
#include "ESP8266.h"
#include "ByzanceClient.h"

typedef enum
{
	HTTP_200_OK			= (int16_t)200,
	HTTP_404_NOT_FOUND	= (int16_t)404,
} HttpErrorCodes_TypeDef;

#define	HTML_SHOW_THREAD_BYZANCE	1
#define	HTML_SHOW_THREAD_CLIENT		1
#define	HTML_SHOW_THREAD_SENDER		1
#define	HTML_SHOW_THREAD_HTTP		1
#define	HTML_SHOW_THREAD_WIFI		1

class YodaG2HttpServer {

public:

	static void init(ExtMem* extmem);
	static void init_eth(EthernetInterface* eth);
	static void init_wifi(ESP8266* wifi);
	static void set_netsource(Netsource_t source);

	static void run();
	static void stop();

	static uint32_t get_stack_size(void);
	static uint32_t get_free_stack(void);
	static uint32_t get_used_stack(void);
	static uint32_t get_max_stack(void);
   
protected:

	/*
	 * Pointers
	 */
	 static EthernetInterface	*_eth;
	 static ESP8266				*_wifi;
	 static Netsource_t			 _netsource;

	 static TCPSocket			*_http_socket;
	 static TCPServer			*_http_server;

	 static ExtMem				*_extmem;

	 static char				*_buffer;

	/*
	 * Thread pointers
	 */
	static Thread *_thread_http;

	 /*
	  * Thread functions
	  */
	 static void thread_http();

	 /*
	  * Odesle HTTP odpoved vcetne hlavicky. Hlavicka se vyrobi uvnitr funkce v zavislosti na kodu, ktery zvolim.
	  */
	 static void send_response(HttpErrorCodes_TypeDef code, string& data);

private:
    
    YodaG2HttpServer() {};
    ~YodaG2HttpServer() {};
};

#endif  /* YODAG2_HTTP_SERVER_H */

#endif  /* TARGET_BYZANCE_YODAG2 */
