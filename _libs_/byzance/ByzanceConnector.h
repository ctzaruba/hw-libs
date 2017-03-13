#ifndef BYZANCE_CONNECTOR_H
#define BYZANCE_CONNECTOR_H

#if defined(TARGET_BYZANCE_YODAG2)

#include "mbed.h"

#include "ByzanceLogger.h"

#ifndef CONNECTOR_DEBUGGING_LEVEL
#define CONNECTOR_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if CONNECTOR_DEBUGGING
	#if CONNECTOR_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define CONNECTOR_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define CONNECTOR_LOG(...);		{}
	#endif

	#if CONNECTOR_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define CONNECTOR_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define CONNECTOR_ERROR(...);		{}
	#endif

	#if CONNECTOR_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define CONNECTOR_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define CONNECTOR_WARNING(...);	{}
	#endif

	#if CONNECTOR_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define CONNECTOR_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define CONNECTOR_INFO(...);	{}
	#endif

	#if CONNECTOR_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define CONNECTOR_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define CONNECTOR_DEBUG(...);		{}
	#endif

	#if CONNECTOR_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define CONNECTOR_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define CONNECTOR_TRACE(...);		{}
	#endif

#else
	#define CONNECTOR_LOG(...);		{}
	#define CONNECTOR_ERROR(...);		{}
	#define CONNECTOR_WARNING(...);	{}
	#define CONNECTOR_INFO(...);		{}
	#define CONNECTOR_DEBUG(...);		{}
	#define CONNECTOR_TRACE(...);		{}
#endif

class ByzanceConnector {

static bool connect();                           

protected:        


private:
   
};


#endif /* defined(TARGET_BYZANCE_YODAG2) */

#endif /* BYZANCE_CONNECTOR_H */
