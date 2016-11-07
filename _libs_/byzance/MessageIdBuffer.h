/*
 * MessageIdBuffer.h
 *
 *  Created on: 27. 10. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_MESSAGEIDBUFFER_H_
#define BYZANCE_MESSAGEIDBUFFER_H_

#include "mbed.h"
#include <string>
#include <deque>
#include "MqttBuffer.h"
#include "ByzanceLogger.h"


#define	MESSAGE_ID_BUFF_CAPACITY	((uint32_t) MQTT_BUFFER_CAPACITY)
#define MESSAGE_ID_BUFF_DBG_EN		(0)


#if MESSAGE_ID_BUFF_DBG_EN
	#define			MESSAGE_ID_BUFF_DBG(...);  		ByzanceLogger::debug(__VA_ARGS__);
#else
	#define			MESSAGE_ID_BUFF_DBG(...);		{}
#endif



struct msg_id_struct {
   string 		msg_id;
   uint8_t		cnt;
};


class MessageIdBuffer{
	public:

		MessageIdBuffer();
		~MessageIdBuffer() {};

		uint32_t add(string & input_string);
		uint32_t remove(string & input_string);
		uint32_t state(string & input_string);


	protected:

		// interni vektor, do ktereho se ukladaji vsechna data
		deque<msg_id_struct>	_msg_list;

		// zamecek tridy
		bool					_locked;

};


#endif /* BYZANCE_MESSAGEIDBUFFER_H_ */
