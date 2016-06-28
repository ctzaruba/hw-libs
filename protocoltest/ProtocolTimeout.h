/*
 * TimeOut.h
 *
 *  Created on: 28. 6. 2016
 *      Author: Viktor
 */


#ifndef PROTOCOLTIMEOUT_H_
#define PROTOCOLTIMEOUT_H_

#include "main.h"


class ProtocolTimeout : public Timer{
protected:

public:
	int32_t lMsTickLastAck;
	int32_t lMsTickRxTimeOut;
	int32_t lMsTickResendTime;

	ProtocolTimeout(){

	};

};


#endif	// PROTOCOLTIMEOUT_H_
