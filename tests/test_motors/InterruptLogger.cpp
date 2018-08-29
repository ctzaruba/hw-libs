/*
 * InterruptLogger.cpp
 *
 *  Created on: 28. 8. 2018
 *      Author: martin
 */
#include "InterruptLogger.h"



MemoryPool<interrupt_log_t, INTERRUPTLOGGER_BUFF_LEN> *InterruptLogger::_mpool = NULL;
Event<void(interrupt_log_t *p)> *InterruptLogger::_event = NULL;
uint32_t InterruptLogger::_alloc_error = 0;

void InterruptLogger::init(EventQueue *queue){
	if(_event == NULL){
		_event = new Event<void(interrupt_log_t *p)>(queue,_myprint);
	}
	if(_mpool == NULL){
		_mpool = new MemoryPool<interrupt_log_t, INTERRUPTLOGGER_BUFF_LEN>;
	}
}

void InterruptLogger::log(const char *prefix,const char* format, ...){
	if(_event == NULL || _mpool == NULL){
		return;	//not initiased yet
	}
	interrupt_log_t *buffer = _mpool->calloc();
	if(buffer == NULL){
		_alloc_error++;
		return;
	}
	va_list arg;
	va_start (arg, format);
	vsnprintf(buffer->arg, 256, format, arg);
	va_end (arg);
	strncpy(buffer->prefix,prefix,32);
	buffer->prefix[31] = 0;
	_event->post(buffer);
}

uint32_t InterruptLogger::get_alloc_error(){
	return _alloc_error;
}



void InterruptLogger::_myprint(interrupt_log_t *p){
	ByzanceLogger::log("%s: %s",p->prefix,p->arg);
	_mpool->free(p);
}



