/*
 * LowpanBuffer.cpp
 *
 *  Created on: 29. 5. 2017
 *      Author: martin
 */

#include "LowpanBuffer.h"

uint8_t LowpanBuffer::_id=0;
extended_msg LowpanBuffer::_msg_list[LOWPAN_BUFFER_MAX_SIZE];

//initiase buffer - has to be called

void LowpanBuffer::init(){
	for(uint8_t i=0; i<LOWPAN_BUFFER_MAX_SIZE;i++){
		_msg_list[i].timer=10+i;	//set timer ids
		_msg_list[i].inuse=false;	//set structs as unused
	}
}

/*
 * add device to buffer
 * adds
 * returns timer id or -1 if buffer is full
 * p - pointer to data array
 * addr - IPv6 destination address
 * len - length of data
 * msg_id - where to store id of msg
 */


int8_t LowpanBuffer::add(uint8_t *p,ns_address *addr, uint16_t len){//int8_t LowpanBuffer::add(uint8_t *p,ns_address *addr, uint16_t len){
	uint8_t free_index=0;
	while(_msg_list[free_index].inuse){
		free_index++;
		if(free_index>=LOWPAN_BUFFER_MAX_SIZE){
			return -1;
		}
		printf("free index %d inuse id %d\n",free_index,_msg_list[free_index].inuse);	//find free index
	}
	_id++;
	_msg_list[free_index].inuse=true;
	_msg_list[free_index].msg_id=_id;
	_msg_list[free_index].tries=0;
	printf("found free index %d\n",free_index);
	memcpy(&_msg_list[free_index].addr,addr,sizeof(ns_address));	//fill address
	p[1]=_id;//_msg_list[free_index].msg[1]=_id;		//vyplnit
	printf("msg id %d\n",_id);
	memcpy(_msg_list[free_index].msg+2,p,len);						//fill data

	return _msg_list[free_index].timer;		//success
}

int8_t LowpanBuffer::get_by_id( uint8_t id , extended_msg **m ){
	for(uint8_t i=0;i<LOWPAN_BUFFER_MAX_SIZE;i++){
		printf("id %d\n",_msg_list[i].msg_id);
		if(_msg_list[i].msg_id==id && _msg_list[i].inuse){
			//printf("returning pointer to msg by timer %d at index %d pointer is %p\n", timer_id,i,&_msg_list[i]);
			*m=&_msg_list[i];
			return 0;
		}
	}
	return -1;
}

int8_t LowpanBuffer::get_by_timer( uint8_t timer_id , extended_msg **m ){
	for(uint8_t i=0;i<LOWPAN_BUFFER_MAX_SIZE;i++){
		if(_msg_list[i].timer==timer_id && _msg_list[i].inuse){
			printf("returning pointer to msg by timer %d at index %d pointer is %p\n", timer_id,i,&_msg_list[i]);
			*m=&_msg_list[i];
			return 0;
		}
	}
	return -1;
}

int8_t LowpanBuffer::erase_by_id(uint8_t id){
	for(uint8_t i=0;i<LOWPAN_BUFFER_MAX_SIZE;i++){
		if(_msg_list[i].msg_id==id){
			_msg_list[i].inuse=false;
		}
	}
}






