/*
 * MqttBuffer.h
 *
 *  Created on: 5. 9. 2016
 *      Author: Ing. Martin Borýsek
 */

#ifndef MQTT_BUFFER_H_
#define MQTT_BUFFER_H_

#define MQTT_BUFFER_CAPACITY			((uint16_t)4)	// Max. pocet zprav v bufferu

#include "mbed.h"
#include <string>
#include <list>
#include "picojson.h"
#include "byzance_debug.h"

#ifndef MQTTBUFFER_DEBUGGING_LEVEL
#define MQTTBUFFER_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if MQTTBUFFER_DEBUGGING
	#if MQTTBUFFER_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define MQTTBUFFER_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define MQTTBUFFER_LOG(...);		{}
	#endif

	#if MQTTBUFFER_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define MQTTBUFFER_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define MQTTBUFFER_ERROR(...);		{}
	#endif

	#if MQTTBUFFER_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define MQTTBUFFER_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define MQTTBUFFER_WARNING(...);	{}
	#endif

	#if MQTTBUFFER_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define MQTTBUFFER_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define MQTTBUFFER_INFO(...);	{}
	#endif

	#if MQTTBUFFER_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define MQTTBUFFER_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define MQTTBUFFER_DEBUG(...);		{}
	#endif

	#if MQTTBUFFER_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define MQTTBUFFER_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define MQTTBUFFER_TRACE(...);		{}
	#endif

#else
	#define MQTTBUFFER_LOG(...);		{}
	#define MQTTBUFFER_ERROR(...);		{}
	#define MQTTBUFFER_WARNING(...);	{}
	#define MQTTBUFFER_INFO(...);		{}
	#define MQTTBUFFER_DEBUG(...);		{}
	#define MQTTBUFFER_TRACE(...);		{}
#endif

#if MQTTBUFFER_DEBUGGING
	#include "ByzanceLogger.h"
#endif

/** 
* \struct message_struct 
* \brief brief TO DO 
* 
* Long description TO DO
*/
struct message_struct {
   string topic;
   string payload;
};

typedef enum
{
	MQTT_BUFFER_OK			= 0x00, // vsechno v pohode
	MQTT_BUFFER_BUSY		= 0x01, // buffer neco processi a ma zamknuty zamecek
	MQTT_BUFFER_FULL		= 0x02, // buffer je plny
	MQTT_BUFFER_EMPTY		= 0x03, // buffer je prazdny
	MQTT_BUFFER_ERROR		= 0x04	// vseobecna chyba
} MqttBuffer_Err_TypeDef;

/**
* \class MqttBuffer
* \brief brief TO DO
*
* Long description TO DO 
*/
class MqttBuffer{

	public:
  
		MqttBuffer();
		~MqttBuffer() {};

		// zamknutí nebo odemknutí mqttbufferu,
		// aby bylo možné s ním pracovat bezpečně ve vláknu


		/** Lock buffer
         *
         * @param	none
         * @return	==0 for success
         * @return	!=0 for error
         */
		MqttBuffer_Err_TypeDef	lock(uint32_t ms = 1000);

		/** Lock buffer
         *
         * @param	none
         * @return ==0 for success
         * @return !=0 for error
         */
		MqttBuffer_Err_TypeDef	unlock();


        /** Get message
         *
         * @param	none
         * @return ==0 for success
         * @return !=0 for error
         */
		MqttBuffer_Err_TypeDef	add_message(message_struct* ms);

		/** Get message
         *
         * @param	none
         * @return ==0 for success
         * @return !=0 for error
         */
		MqttBuffer_Err_TypeDef	pick_up_message(message_struct *ms);

		/** Get message
         *
         * @param	none
         * @return ==0 for success
         * @return !=0 for error
         */
		MqttBuffer_Err_TypeDef  get_only_message(message_struct *ms);


        /**	Delete all messages in the list
         *
         * @param	none
         * @return	none
         */
		MqttBuffer_Err_TypeDef	clear();

		/** Get size of the list
         *
         * @param	none
         * @return	Number of allocated messages
         */
		MqttBuffer_Err_TypeDef	size(uint32_t *size);

	protected:

		// interni vektor, do ktereho se ukladaji vsechna data
		list<message_struct>	_msg_list;
		Mutex _mutex;
    
};


uint32_t get_json_msg_id(message_struct * msg_in, string * out_string);

#endif /* MQTT_BUFFER_H_ */
