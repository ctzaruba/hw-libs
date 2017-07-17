#if defined(TARGET_BYZANCE_YODAG2) || \
    defined(TARGET_BYZANCE_YODAG3E)

#ifndef YODA_HTML_PARSER
#define YODA_HTML_PARSER

#include "mbed.h"
#include "YODA_general.h"
#include "YODA_HttpServer.h"
#include "enum_http.h"
#include "LowpanBR.h"

#ifndef PARSER_DEBUGGING_LEVEL
#define PARSER_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if PARSER_DEBUGGING
	#if PARSER_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define PARSER_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define PARSER_LOG(...);		{}
	#endif

	#if PARSER_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define PARSER_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define PARSER_ERROR(...);		{}
	#endif

	#if PARSER_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define PARSER_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define PARSER_WARNING(...);	{}
	#endif

	#if PARSER_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define PARSER_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define PARSER_INFO(...);	{}
	#endif

	#if PARSER_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define PARSER_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define PARSER_DEBUG(...);		{}
	#endif

	#if PARSER_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define PARSER_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define PARSER_TRACE(...);		{}
	#endif

#else
	#define PARSER_LOG(...);		{}
	#define PARSER_ERROR(...);		{}
	#define PARSER_WARNING(...);	{}
	#define PARSER_INFO(...);		{}
	#define PARSER_DEBUG(...);		{}
	#define PARSER_TRACE(...);		{}
#endif

/*
 * Co všechno se bude zobrazovat v HTML stránce
 */
#define	HTML_SHOW_THREAD_BYZANCE	1
#define	HTML_SHOW_THREAD_CLIENT		1
#define	HTML_SHOW_THREAD_SENDER		0
#define	HTML_SHOW_THREAD_HTTP		1

#if defined(TARGET_BYZANCE_YODAG2)
#define	HTML_SHOW_THREAD_WIFI		0
#define	HTML_SHOW_THREAD_LOWPANBR	0
#endif

#if defined(TARGET_BYZANCE_YODAG3E)
#define	HTML_SHOW_THREAD_WIFI		0
#define	HTML_SHOW_THREAD_LOWPANBR	1
#endif

/*
 * HANDLED HTML PAGES
 */
#define HTML_PAGE_HOME				(const char*)"GET / HTTP/"
#define HTML_PAGE_VERSION			(const char*)"GET /version HTTP/"
#define HTML_PAGE_THREADS			(const char*)"GET /threads HTTP/"
#define HTML_PAGE_FAVICON			(const char*)"GET /favicon HTTP/"
#define HTML_PAGE_INFO				(const char*)"GET /info HTTP/"
#define HTML_PAGE_DEVICES			(const char*)"GET /devices HTTP/"
#define HTML_PAGE_INPUTS			(const char*)"GET /inputs HTTP/"
#define HTML_PAGE_SETTINGS			(const char*)"GET /settings HTTP/"

/*
 * FORM handling
 */
#define HTML_FORM_NORMAL_BROKER		(const char*)"POST /settings-normal-broker HTTP/"
#define HTML_FORM_BACKUP_BROKER		(const char*)"POST /settings-backup-broker HTTP/"
#define HTML_FORM_WIFI				(const char*)"POST /settings-wifi HTTP/"
#define HTML_FORM_OTHER				(const char*)"POST /settings-other HTTP/"
#define HTML_FORM_RESTART			(const char*)"POST /settings-restart HTTP/"

class HTMLParser {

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

	/** 
     *
     * TODO add long description
     *
     * @return TODO doplnit
     */
	static HttpError_t parse(string& request, string& response);
   
protected:

	static char*				_buffer;
	static ExtMem*				_extmem;
	static struct_config_yoda*	_config;

private:
    
    HTMLParser() {};
    ~HTMLParser() {};
};

#endif  /* YODA_HTML_PARSER */

#endif  /* TARGETS DEFINED */
