#ifndef BYZANCE_JSON_H
#define BYZANCE_JSON_H

#include "mbed.h"
#include "ByzanceLogger.h"
#include "byzance_debug.h"
#include "byzance_config.h"
#include "MqttBuffer.h"
#include "picojson.h"
#include "error_codes.h"

#ifndef JSON_DEBUGGING_LEVEL
#define JSON_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if JSON_DEBUGGING
	#if JSON_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define JSON_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define JSON_LOG(...);		{}
	#endif

	#if JSON_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define JSON_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define JSON_ERROR(...);		{}
	#endif

	#if JSON_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define JSON_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define JSON_WARNING(...);	{}
	#endif

	#if JSON_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define JSON_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define JSON_INFO(...);	{}
	#endif

	#if JSON_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define JSON_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define JSON_DEBUG(...);		{}
	#endif

	#if JSON_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define JSON_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define JSON_TRACE(...);		{}
	#endif

#else
	#define JSON_LOG(...);		{}
	#define JSON_ERROR(...);		{}
	#define JSON_WARNING(...);	{}
	#define JSON_INFO(...);		{}
	#define JSON_DEBUG(...);		{}
	#define JSON_TRACE(...);		{}
#endif

/**
* \class ByzanceJson 
* \brief brief TO DO.  
* 
* Description TO DO 
*/
class ByzanceJson {

	public:
		
		/**
		* Validate 
		* \param
		* \param 
		* \return
		*/
		static uint32_t validate(message_struct *msg, picojson::value& json);
		
		/**
		* show 
		* \param
		* \param 
		* \return
		*/
		static void 	show(picojson::value& json);
		
		/**
		* show 
		* \param
		* \param 
		* \return
		*/
		static void 	show(picojson::object& json);

	protected:                              


	private:
		
		/**
		* TO DO  
		*/
		ByzanceJson() {};
		~ByzanceJson() {};
};

#endif /* BYZANCE_JSON_H */
