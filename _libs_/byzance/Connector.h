#ifndef CONNECTOR_H
#define CONNECTOR_H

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

#define CONNECTOR_CRC_REQUIRED 1

/**
* \class Connector
* \brief brief TO DO
* 
* Description TO DO
*/
class Connector {

	public:

		/**
		* Connector 
		*
		* \param
		* \param 
		*/
		Connector(Serial *serial);

		/**
		* prefix
		*
		* \param
		* \param 
		* \return
		*/
		void prefix(char* prefix);

		/**
		* read 
		*
		* \param
		* \param 
		* \return
		*/
		int read(char* msg);

		/**
		* write
		*
		* \param
		* \param 
		* \return
		*/
		int write(const char* format, ...);

		/**
		* lock 
		*
		* \param
		* \param 
		* \return
		*/
		int lock();

		/**
		* unlock 
		*
		* \param
		* \param 
		* \return
		*/
		int unlock();

		/**
		* get_locked 
		*
		* \param
		* \param 
		* \return
		*/
		bool get_locked();

		/**
		* attach_incomming 
		*
		* \param
		* \param 
		*/
	    void attach_incomming(void (*function)(void));
	
	    template<typename T>
	    void attach_incomming(T *object, void (T::*member)(void)) {
	    	_msg_incomming.attach(object, member);
	    }

	protected:

		/**
		*  _received_char
		*
		* \param
		* \param 
		*/
		void	_received_char();

	private:

		Callback<void(void)>	_msg_incomming;

		Serial*	_serial;
		string	_msg;
		string	_msg_buffered;
		bool	_msg_valid;

		volatile bool	_busy;

		volatile bool	_locked;
  
};

#endif /* CONSOLE_H */
