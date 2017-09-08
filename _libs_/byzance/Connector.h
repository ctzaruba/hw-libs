#ifndef CONNECTOR_H
#define CONNECTOR_H

#if defined(TARGET_BYZANCE_YODAG3E)

#include "mbed.h"
#include "byzance_debug.h"
#include "ByzanceLogger.h"
#include "support_functions.h"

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

#define CONNECTOR_MESSAGE_SIZE 512

class Connector {

	public:

		Connector(Serial *serial);

		void prefix(char* prefix);

		int read(char* msg);

		int write(const char* format, ...);

		void lock();

		void unlock();

	    void attach_incomming(void (*function)(void));

	    template<typename T>
	    void attach_incomming(T *object, void (T::*member)(void)) {
	    	_msg_incomming.attach(object, member);
	    }

	protected:

		void	_received_char();

	private:

		Callback<void(void)>	_msg_incomming;

		Serial*	_serial;
		string	_msg;
		bool	_msg_valid;

		volatile bool	_busy;

		volatile bool	_locked;
  
};
#endif /* TARGET DEFINE */


#endif /* CONSOLE_H */
