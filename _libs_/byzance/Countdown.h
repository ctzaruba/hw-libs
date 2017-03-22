#ifndef BYZANCE_COUNTDOWN_H
#define BYZANCE_COUNTDOWN_H

#include "mbed.h"

#include "ByzanceLogger.h"

#ifndef COUNTDOWN_DEBUGGING_LEVEL
#define COUNTDOWN_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if COUNTDOWN_DEBUGGING
	#if COUNTDOWN_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define COUNTDOWN_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define COUNTDOWN_LOG(...);		{}
	#endif

	#if COUNTDOWN_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define COUNTDOWN_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define COUNTDOWN_ERROR(...);		{}
	#endif

	#if COUNTDOWN_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define COUNTDOWN_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define COUNTDOWN_WARNING(...);	{}
	#endif

	#if COUNTDOWN_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define COUNTDOWN_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define COUNTDOWN_INFO(...);	{}
	#endif

	#if COUNTDOWN_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define COUNTDOWN_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define COUNTDOWN_DEBUG(...);		{}
	#endif

	#if COUNTDOWN_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define COUNTDOWN_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define COUNTDOWN_TRACE(...);		{}
	#endif

#else
	#define COUNTDOWN_LOG(...);		{}
	#define COUNTDOWN_ERROR(...);		{}
	#define COUNTDOWN_WARNING(...);	{}
	#define COUNTDOWN_INFO(...);		{}
	#define COUNTDOWN_DEBUG(...);		{}
	#define COUNTDOWN_TRACE(...);		{}
#endif

#ifndef COUNTDOWN_H
#define COUNTDOWN_H

#include "mbed.h"

class Countdown {

  public:
      
      Countdown(void);
      Countdown(int ms);    
      
      bool  expired();
      
      void  countdown_ms(unsigned long ms);
      
      void  countdown(int seconds);
      
      int   left_ms();
      
  private:
      Timer t;
      long interval_end_ms = 0;
};

#endif /* COUNTDOWN_H */

#endif /* COUNTDOWN_H */
