/*
 * MqttBuffer.h
 *
 *  Created on: 5. 9. 2016
 *      Author: Ing. Martin Borýsek
 */

#ifndef MQTT_BUFFER_H_
#define MQTT_BUFFER_H_

// enable or disable debug
#define MQTT_BUFFER_DEBUG_ENABLE 		0

#define MQTT_BUFFER_CAPACITY			((uint16_t)10)	// Max. pocet pripojitelnych zarizeni

#include "mbed.h"
#include <string>
#include <list>

#if MQTT_BUFFER_DEBUG_ENABLE
	#include "ByzanceLogger.h"
#endif

struct message_struct {
   string topic_name;
   string payload;
};

class MqttBuffer{

	public:
  
		MqttBuffer();
		~MqttBuffer() {};

		char		add_message(message_struct ms);
		char		get_message(message_struct *ms);

		void 		clear();

		uint32_t	size();

	protected:

		// interni vektor, do ktereho se ukladaji vsechna data
		list<message_struct> _msg_list;
    
};

#endif /* MQTT_BUFFER_H_ */
