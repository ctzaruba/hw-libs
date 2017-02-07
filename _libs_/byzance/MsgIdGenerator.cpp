/*
 * MessageIdGenerator.cpp
 *      Author: Martin
 */

#include "MsgIdGenerator.h"

uint32_t MsgIdGenerator::_last_id;

void MsgIdGenerator::init(){
	_last_id = 0;
}

void MsgIdGenerator::generate(uint32_t *msgid){
	
	*msgid = _last_id;
	_last_id++;
}
