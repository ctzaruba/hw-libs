/*
 * InterruptLogger.h
 *
 *  Created on: 28. 8. 2018
 *      Author: martin
 */

#ifndef INTERRUPTLOGGER_H_
#define INTERRUPTLOGGER_H_

#include "mbed.h"
#include "ByzanceLogger.h"

#define INTERRUPTLOGGER_BUFF_LEN 10

typedef struct {
	char arg[256];
	char prefix[32];
} interrupt_log_t;

class InterruptLogger{

public:

	static void init(EventQueue *queue);

	static void log(const char *prefix,const char* format, ...);

	static uint32_t get_alloc_error();

protected:
	static MemoryPool<interrupt_log_t, INTERRUPTLOGGER_BUFF_LEN> *_mpool;
	static Event<void(interrupt_log_t *p)> *_event;
	static uint32_t _alloc_error;

	static void _myprint(interrupt_log_t *p);

private:
	InterruptLogger();

};



#endif /* INTERRUPTLOGGER_H_ */
