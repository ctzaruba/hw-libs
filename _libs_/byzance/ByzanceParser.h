
#ifndef BYZANCEPARSER_H
#define BYZANCEPARSER_H
 
#include "ByzanceTypes.h"
#include "byzance_debug.h"
#include "ByzanceLogger.h"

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

/**
* \class ByzanceParser
* \brief brief TO DO. 
*
* Description to do 
*/ 
class ByzanceParser {
public:

	/**
	* constructor 
	* 
	* \param
	* \param
	*/ 
    ByzanceParser(char *value, int valueLen);
    ~ByzanceParser();
	
	/**
	* getByzanceInt
	* 
	* \param
	* \return
	*/
    ByzanceInt getByzanceInt(const char position);
	
	/**
	* getByzanceString
	* 
	* \param
	* \return
	*/
    ByzanceString getByzanceString(const char position);
	
	/**
	* getByzanceBool
	* 
	* \param
	* \return
	*/
    ByzanceBool getByzanceBool(const char position);
	
	/**
	* getByzanceFloat
	* 
	* \param
	* \return
	*/
    ByzanceFloat getByzanceFloat(const char position);

protected:
    char *_value;
    int _valueLen;
    int _pointer;
    bool _end;

    char _argTypes[8];

	/**
	* reverseCopy
	*
	* \param 
	* \param 
	* \param
	*/
    void reverseCopy(void *dst, const void *src, size_t n);
};

#endif /* BYZANCEPARSER_H */
