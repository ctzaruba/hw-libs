#ifndef BYZANCE_MAIN_H
#define BYZANCE_MAIN_H

#include "ByzanceLogger.h"
#include "byzance_debug.h"

#ifndef MAIN_DEBUGGING_LEVEL
#define MAIN_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if MAIN_DEBUGGING
	#if MAIN_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define MAIN_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define MAIN_LOG(...);		{}
	#endif

	#if MAIN_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define MAIN_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define MAIN_ERROR(...);		{}
	#endif

	#if MAIN_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define MAIN_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define MAIN_WARNING(...);	{}
	#endif

	#if MAIN_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define MAIN_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define MAIN_INFO(...);	{}
	#endif

	#if MAIN_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define MAIN_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define MAIN_DEBUG(...);		{}
	#endif

	#if MAIN_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define MAIN_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define MAIN_TRACE(...);		{}
	#endif

#else
	#define MAIN_LOG(...);		{}
	#define MAIN_ERROR(...);		{}
	#define MAIN_WARNING(...);	{}
	#define MAIN_INFO(...);		{}
	#define MAIN_DEBUG(...);		{}
	#define MAIN_TRACE(...);		{}
#endif

void pre_init();
void init();
void loop();

#endif  /* BYZANCE_MAIN_H */
