/*
 * MessageIdGenerator.h
 *
 *  Created on: 27. 10. 2016
 *      Author: Martin
 */

#ifndef MSGIDGENERATOR_H_
#define MSGIDGENERATOR_H_

#include "mbed.h"
#include "ByzanceLogger.h"

class MsgIdGenerator{

	public:

		static void init();
		static void generate(uint32_t *msgid);

	protected:
  
		static uint32_t _last_id;

		MsgIdGenerator() {};
		~MsgIdGenerator() {};

};

#endif /* MSGIDGENERATOR_H_ */
