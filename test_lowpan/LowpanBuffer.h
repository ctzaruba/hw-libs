/*
 * LowpanBuffer.h
 *
 *  Created on: 29. 5. 2017
 *      Author: martin
 */

#ifndef LOWPANBUFFER_H_
#define LOWPANBUFFER_H_

#include "mbed.h"
#include "ns_address.h"
#define LOWPAN_BUFFER_MAX_SIZE 5

typedef struct extended_msg{
	uint8_t msg[SEND_BUF_SIZE];
	bool inuse;
	uint8_t tries;
	uint8_t timer;
	uint8_t msg_id;
	uint16_t len;
};

class LowpanBuffer {
public:
	static int8_t add(uint8_t *msg,ns_address *addr, uint16_t len);
	static int8_t get_by_id(uint8_t id, extended_msg *m);
	static int8_t get_by_timer(uint8_t timer_id, extended_msg *m);
	static int8_t erase_by_id(uint8_t id);
protected:
	static vector<extended_msg> _msg_list;
	static uint8_t _id;
	static bool _timers[LOWPAN_BUFFER_MAX_SIZE];
	static int8_t _get_free_timer();

};



#endif /* LOWPANBUFFER_H_ */
