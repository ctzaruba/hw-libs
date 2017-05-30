/*
 * LowpanBuffer.h
 *
 *  Created on: 29. 5. 2017
 *      Author: martin
 */

#ifndef BYZANCE_LOWPANBUFFER_H_
#define BYZANCE_LOWPANBUFFER_H_

#include "mbed.h"
#include <stdint.h>
#include "ns_address.h"
#define LOWPAN_BUFFER_MAX_SIZE 5

#define SEND_BUF_SIZE 1600

typedef struct extended_msg{
	uint8_t msg[SEND_BUF_SIZE];
	bool inuse;
	uint8_t tries;
	uint8_t timer;
	uint8_t msg_id;
	uint16_t len;
	ns_address addr;
};

class LowpanBuffer {
public:
	static void init();
	static int8_t add(uint8_t *p,ns_address *addr, uint16_t len, uint8_t *msg_id);
	static int8_t get_by_id(uint8_t id, extended_msg **m);
	static int8_t get_by_timer(uint8_t timer_id, extended_msg **m);
	static int8_t erase_by_id(uint8_t id);
protected:
	//static vector<extended_msg> _msg_list;
	static extended_msg _msg_list[LOWPAN_BUFFER_MAX_SIZE];
	static uint8_t _id;
	static int8_t _get_free_timer();

};



#endif /* BYZANCE_LOWPANBUFFER_H_ */
