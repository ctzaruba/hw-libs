#if defined(TARGET_BYZANCE_YODAG2) || \
    defined(TARGET_BYZANCE_YODAG3E)

#ifndef YODA_HTML_PARSER
#define YODA_HTML_PARSER

#include "mbed.h"
#include "YODA_general.h"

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

typedef enum
{
	HTTP_200_OK			= (int16_t)200,
	HTTP_404_NOT_FOUND	= (int16_t)404,
} HttpError_t;

class HTMLParser {

public:

    /** init
     *
     * TODO add long description
     *
     * @param extmem TODO doplnit
     */
	static void init(ExtMem* extmem);

	/** 
     *
     * TODO add long description
     *
     * @return TODO doplnit
     */
	static HttpError_t parse(string& request, string& response);
   
protected:

	static char* _buffer;
	static ExtMem* _extmem;

private:
    
    HTMLParser() {};
    ~HTMLParser() {};
};

#endif  /* YODA_HTML_PARSER */

#endif  /* TARGETS DEFINED */
