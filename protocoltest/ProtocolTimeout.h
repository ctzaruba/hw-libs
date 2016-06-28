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
	int32_t lLastAck;		// Cas posledniho prijateho ACK.
	int32_t lRxTout;	// Mazani Rx bufferu (zbytky) po dobe necinnosti.
	int32_t lResendTime;	// Pro opakovani prenosu pri chybach.

	ProtocolTimeout(){

	};
};


#endif	// PROTOCOLTIMEOUT_H_
