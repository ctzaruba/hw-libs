/*
 * DeviceList.h
 *
 *  Created on: 11. 7. 2016
 *      Author: Viktor, Martin
 */
#if defined(TARGET_BYZANCE_YODAG2)

#include "MqttBuffer.h"

MqttBuffer::MqttBuffer(){
	_msg_list.clear();
}

/**
 * @brief	Get message
 * @param	none
 * @retval	==0 for success
 * 			!=0 for error
 */
char  MqttBuffer::add_message(message_struct ms){

	if(_msg_list.size()>=MQTT_BUFFER_CAPACITY) return -1;

	// uloží na konec
	_msg_list.push_back(ms);

	return 0;
}

/**
 * @brief	Get message
 * @param	none
 * @retval	==0 for success
 * 			!=0 for error
 */
char  MqttBuffer::get_message(message_struct *ms){

	if(_msg_list.size()){
		// vyčte první prvek
		*ms = _msg_list.front();
		// smaže první prvek
		_msg_list.pop_front();
	} else {
		return -1;
	}

	return 0;
}

/**
 * @brief	Get size of the list
 * @param	none
 * @retval	Number of allocated messages
 */
uint32_t MqttBuffer::size(){
	return _msg_list.size();
}

/**
 * @brief	Delete all messages in the list
 * @param	none
 * @retval	none
 */
void MqttBuffer::clear(){
	_msg_list.clear();
}

#endif
