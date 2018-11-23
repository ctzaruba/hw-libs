#ifndef CONSOLE_H
#define CONSOLE_H

#include "mbed.h"

#include "ByzanceClient.h"
#include "ByzanceLogger.h"
#include "picojson.h"
#include "MqttBuffer.h"

typedef enum {
	CONSOLE_LOGTYPE_ERROR	= 0x00,
	CONSOLE_LOGTYPE_WARN	= 0x01,
	CONSOLE_LOGTYPE_DEBUG	= 0x02,
	CONSOLE_LOGTYPE_INFO	= 0x03,
	CONSOLE_LOGTYPE_TRACE	= 0x04,
	CONSOLE_LOGTYPE_LOG		= 0x05
} Logtype_t;

#define CONSOLE_MESSAGE_SIZE	128

/** 
* \class Console
* \brief TO DO 
* 
* Description
*/
class Console {

	// list of classes that can access protected functions
	friend class Byzance;
	friend class MQTTInfo;
	friend class MQTTSettings;

	public:
		
		/** 
		* error
		*
		* \param
		* \param 
		* \return
		*/
		static bool error(const char* format, ...);
		
		/** 
		* warn
		*
		* \param
		* \param 
		* \return
		*/
		static bool warn(const char* format, ...);
		
		/** 
		* debug
		*
		* \param
		* \param
		* \return
		*/
		static bool debug(const char* format, ...);

		/**
		* info
		* 
		* \param
		* \param 
		* \return
		*/
		static bool info(const char* format, ...);
		
		/** 
		* trace
		*
		* \param
		* \param
		* \return
		*/
		static bool trace(const char* format, ...);

		/**
		* log
		* 
		* \param
		* \param 
		* \return
		*/
		static bool log(const char* format, ...);

		/** 
		* enabled
		* 
		* \param
		* \param 
		* \return
		*/
		static bool enabled();

	protected:
		
		/** 
		* enable
		* 
		* \param
		* \param 
		* \return
		*/
		static void enable(bool en);

	private:
		
		/** 
		* send
		* 
		* \param
		* \param 
		* \return
		*/
		static bool send(Logtype_t type, char* data);

		static bool _enabled;

		/**
		 * Private constructor and destructor
		 */
		Console() {};
		~Console() {};
};

#endif /* CONSOLE_H */
