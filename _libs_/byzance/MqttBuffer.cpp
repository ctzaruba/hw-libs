/*
 * DeviceList.h
 *
 *  Created on: 11. 7. 2016
 *      Author: Viktor, Martin
 */
//#if defined(TARGET_BYZANCE_YODAG2)

#include "MqttBuffer.h"

MqttBuffer::MqttBuffer(){
	_locked = true;
	_msg_list.clear();
	_locked = false;
}

/**
 * @brief	Get message
 * @param	none
 * @retval	==0 for success
 * 			!=0 for error
 */
MqttBuffer_Err_TypeDef  MqttBuffer::add_message(message_struct ms){

	// zamknuty zamecek
	if(_locked) return MQTT_BUFFER_BUSY;

	// funkce size se lockne sama
	if(_msg_list.size()>=MQTT_BUFFER_CAPACITY){
		return MQTT_BUFFER_FULL;
	}

	_locked = true;
	// uloží na konec
	// todo: throws exception on failure
	_msg_list.push_back(ms);

	_locked = false;

	return MQTT_BUFFER_OK;
}

/**
 * @brief	Get message
 * @param	none
 * @retval	==0 for success
 * 			!=0 for error
 */
MqttBuffer_Err_TypeDef  MqttBuffer::pick_up_message(message_struct *ms){

	// zamknuty zamecek
	if(_locked) return MQTT_BUFFER_BUSY;

	_locked = true;

	if(_msg_list.size()){
		// vyčte první prvek
		*ms = _msg_list.front();
		// smaže první prvek
		// todo: throws exception on failure
		_msg_list.pop_front();

	} else {
		_locked = false;
		return MQTT_BUFFER_EMPTY;
	}

	_locked = false;

	return MQTT_BUFFER_OK;
}


/**
 * @brief	Get message
 * @param	none
 * @retval	==0 for success
 * 			!=0 for error
 */
MqttBuffer_Err_TypeDef  MqttBuffer::get_only_message(message_struct *ms){

	// zamknuty zamecek
	if(_locked) return MQTT_BUFFER_BUSY;

	_locked = true;

	if(_msg_list.size()){
		// vyčte první prvek
		*ms = _msg_list.front();

	} else {
		_locked = false;
		return MQTT_BUFFER_EMPTY;
	}

	_locked = false;

	return MQTT_BUFFER_OK;
}

/**
 * @brief	Get size of the list
 * @param	none
 * @retval	Number of allocated messages
 */
MqttBuffer_Err_TypeDef MqttBuffer::size(uint32_t *size){

	// zamknuty zamecek
	if(_locked) return MQTT_BUFFER_BUSY;

	_locked = true;
	*size = _msg_list.size();
	_locked = false;
	return MQTT_BUFFER_OK;
}

/**
 * @brief	Delete all messages in the list
 * @param	none
 * @retval	none
 */
MqttBuffer_Err_TypeDef MqttBuffer::clear(){
	// zamknuty zamecek
	if(_locked) return MQTT_BUFFER_BUSY;

	_locked = true;
	_msg_list.clear();
	_locked = false;
	return MQTT_BUFFER_OK;
}

//#endif
