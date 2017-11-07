#ifndef BYZANCE_COUNTDOWN_H
#define BYZANCE_COUNTDOWN_H

#include "mbed.h"

#include "ByzanceLogger.h"
#include "byzance_debug.h"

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

#include "mbed.h"

/** 
* \class Countdown
* \brief Brief TO DO 
*
* Description TO DO 
*/
class Countdown {

  public:

      /** TODO add brief
       *
       * TODO add long description
       *
       * \return Countdown
       */
      Countdown();

      ~Countdown();

      /** TODO add brief
       *
       * TODO add long description
       *
       * \param ms TODO doplnit
       *
       * \return bool TODO doplnit
       */
      Countdown(unsigned long ms);

      /** Expired
       *
       * TODO add long description
       *
       * \return bool TODO doplnit
       */
      bool  expired();

      /** Expireed
       *
       * TODO add long description
       *
       * \param ms TODO doplnit
       */
      void  countdown_ms(unsigned long ms);

      /** Expireed
       *
       * TODO add long description
       *
       * \param seconds TODO doplnit
       */
      void  countdown(unsigned long seconds);

      /** left_ms
       *
       * TODO add long description
       *
       * \return bool TODO doplnit
       */
      unsigned long left_ms();
      
  private:
      Timer t;
      unsigned long interval_end_ms = 0;
};

#endif /* BYZANCE_COUNTDOWN_H */
