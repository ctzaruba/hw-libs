/*
 * LowpanBuffer.cpp
 *
 *  Created on: 29. 5. 2017
 *      Author: martin
 */

#include "LowpanBuffer.h"

uint8_t LowpanBuffer::_id=0;
bool LowpanBuffer::_timers=true;

int8_t LowpanBuffer::add(uint8_t *p,ns_address *addr, uint16_t len){
	if(_msg_list.size()>LOWPAN_BUFFER_MAX_SIZE){
		return -1;
	}
	extended_msg msg;
	memcpy(msg.msg,p,len);
	msg.inuse=true;
	msg.msg_id=_id++;
	msg.timer=_get_free_timer()+10;
	msg.tries=0;
	msg.len=len;
	_msg_list.push_back(msg);
}

int8_t LowpanBuffer::get_by_id(uint8_t id, extended_msg *m){
	extended_msg *msg;
	for(uint8_t i=0;i<_msg_list.size();i++){
		msg=_msg_list.at(i);
		if(msg->msg_id==id){
			m=msg;
			break;
		}
	}
}

int8_t LowpanBuffer::get_by_timer(uint8_t timer_id, extended_msg *m){
	extended_msg *msg;
	for(uint8_t i=0;i<_msg_list.size();i++){
		msg=_msg_list.at(i);
		if(msg->timer==timer_id-10){
			m=msg;
			break;
		}
	}
}

int8_t LowpanBuffer::erase_by_id(uint8_t id){
	extended_msg *msg;
	for(uint8_t i=0;i<_msg_list.size();i++){
		msg=_msg_list.at(i);
		if(msg->msg_id==id){
			_msg_list.erase(_msg_list.begin()+i);
		}
	}
}

int8_t LowpanBuffer::_get_free_timer(){
	uint8_t i=0;
	while(i < LOWPAN_BUFFER_MAX_SIZE && !_timers[i++]);
	if(i != LOWPAN_BUFFER_MAX_SIZE)
		return i-1;
	return -1;
}




