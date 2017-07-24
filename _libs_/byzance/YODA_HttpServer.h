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
#include "enum_http.h"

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

typedef enum : unsigned char {
	HTTP_METHOD_UNKNOWN,
	HTTP_METHOD_GET,
	HTTP_METHOD_POST
} HttpMethod_t;

typedef enum : unsigned char {
	HTTP_TYPE_UNKNOWN,
	HTTP_TYPE_APPLICATION_X_WWW_FORM_URLENCODED,
} HttpType_t;

struct struct_http_request {
	HttpMethod_t	method;
	char 			url[32];
	size_t			length;
	HttpType_t		type;
};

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
	static void init_itf(NetworkInterface* itf);

	 /** If requested page match pattern, callback is called
     *
     * TODO add long description
     *
     * @param TODO doplnit
     */
	static void on(const char* url, void (*function)(void));

	 /** TODO
	 *
	 * TODO add long description
	 *
	 * @param TODO doplnit
	 */
	static void on_not_found(const char* url, void (*function)(void));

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
	static NetworkInterface*	_itf;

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

	static bool _find_label(string& request, const char* label, string& result);

	static void _create_header(HttpError_t code, string& header, size_t len);

	static void _send_response(string& data);

	static void _print_request(struct_http_request* r);

	static void _state_changed(void);

	//static void _state_changed_sock(void);

private:
    
    YODAHttpServer() {};
    ~YODAHttpServer() {};
};

#endif  /* YODA_HTTP_SERVER_H */

#endif  /* TARGETS DEFINED */
