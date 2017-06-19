#if defined(TARGET_BYZANCE_YODAG2) || \
    defined(TARGET_BYZANCE_YODAG3E)

#ifndef YODA_HTTP_SERVER_H
#define YODA_HTTP_SERVER_H

#include "mbed.h"
#include "YODA_HTMLParser.h"
#include "YODA_general.h"
#include "byzance_debug.h"
#include "MQTTClient.h"
#include "extmem_config.h"
#include "byzance_config.h"
#include "ESP8266.h"
#include "ByzanceClient.h"
#include "struct_binary.h"
#include "struct_mqtt.h"
#include "struct_wifi_credentials.h"

#ifndef SERVER_DEBUGGING_LEVEL
#define SERVER_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if SERVER_DEBUGGING
	#if SERVER_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define SERVER_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define SERVER_LOG(...);		{}
	#endif

	#if SERVER_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define SERVER_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define SERVER_ERROR(...);		{}
	#endif

	#if SERVER_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define SERVER_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define SERVER_WARNING(...);	{}
	#endif

	#if SERVER_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define SERVER_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define SERVER_INFO(...);	{}
	#endif

	#if SERVER_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define SERVER_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define SERVER_DEBUG(...);		{}
	#endif

	#if SERVER_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define SERVER_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define SERVER_TRACE(...);		{}
	#endif

#else
	#define SERVER_LOG(...);		{}
	#define SERVER_ERROR(...);		{}
	#define SERVER_WARNING(...);	{}
	#define SERVER_INFO(...);		{}
	#define SERVER_DEBUG(...);		{}
	#define SERVER_TRACE(...);		{}
#endif

/*
 * Co všechno se bude zobrazovat v HTML stránce
 */
#define    HTML_SHOW_THREAD_BYZANCE		1
#define    HTML_SHOW_THREAD_CLIENT		1
#define    HTML_SHOW_THREAD_SENDER		0
#define    HTML_SHOW_THREAD_HTTP		1

#if defined(TARGET_BYZANCE_YODAG2)
#define    HTML_SHOW_THREAD_WIFI		1
#endif

#if defined(TARGET_BYZANCE_YODAG3E)
#define    HTML_SHOW_THREAD_WIFI		0
#endif

class YODAHttpServer {

public:

    /** init
     *
     * TODO add long description
     *
     * @param extmem TODO doplnit
     */
	static void init(ExtMem* extmem);

    /** init
     *
     * TODO add long description
     *
     * @param extmem TODO doplnit
     */
	static void init_config(struct_config_yoda* config);

	 /** init_eth
      *
      * TODO add long description
      *
      * @param eth TODO doplnit
      */
	static void init_eth(EthernetInterface* eth);

	 /** init_wifi
      *
      * TODO add long description
      *
      * @param wifi TODO doplnit
      */
	static void init_wifi(ESP8266* wifi);

	 /** set_netsource
      *
      * TODO add long description
      *
      * @param source TODO doplnit
      */
	static void set_netsource(Netsource_t source);


    /** run
     *
     * TODO add long description
     *
     */
	static void run();

	 /** stop
      *
      * TODO add long description
      *
      */
	static void stop();


    /** get_stack_size
     *
     * TODO add long description
     *
     * @return TODO doplnit
     */
	static uint32_t get_stack_size(void);

	/** get_free_stack
     *
     * TODO add long description
     *
     * @return TODO doplnit
     */
	static uint32_t get_free_stack(void);

	/** get_used_stack
     *
     * TODO add long description
     *
     * @return TODO doplnit
     */
	static uint32_t get_used_stack(void);

	/** get_max_stack
     *
     * TODO add long description
     *
     * @return TODO doplnit
     */
	static uint32_t get_max_stack(void);

	/** get_state
     *
     * TODO add long description
     *
     * @return TODO doplnit
     */
	static Thread::State get_state(void);

	/** get_priority
     *
     * TODO add long description
     *
     * @return TODO doplnit
     */
	static osPriority get_priority(void);
   
protected:

	/*
	 * Pointers
	 */
	 static EthernetInterface*	_eth;
	 static ESP8266*			_wifi;
	 static Netsource_t			_netsource;

	 static TCPSocket*			_http_socket;
	 static TCPServer*			_http_server;

	 static ExtMem*				_extmem;

	 static char*				_buffer;

	/*
	 * Thread pointers
	 */
	static Thread*				_thread_http;

	static struct_config_yoda*	_config;

	 /*
	  * Thread functions
	  */
	 static void _thread_http_function();

	 /*
	  * Odesle HTTP odpoved vcetne hlavicky. Hlavicka se vyrobi uvnitr funkce v zavislosti na kodu, ktery zvolim.
	  */
	 static void _send_response(HttpError_t code, string& data);

	 static void _state_changed(void);

	 static void _state_changed_sock(void);

private:
    
    YODAHttpServer() {};
    ~YODAHttpServer() {};
};

#endif  /* YODA_HTTP_SERVER_H */

#endif  /* TARGETS DEFINED */
