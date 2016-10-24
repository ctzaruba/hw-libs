/*
 * TimeOut.h
 *
 *  Created on: 28. 6. 2016
 *      Author: Viktor
 */


#ifndef PROTOCOLTIMEOUT_H_
#define PROTOCOLTIMEOUT_H_

#include "mbed.h"
#include <Timer.h>

class ProtocolTimeout : public Timer {
protected:

public:
	volatile int32_t lLastAck;		// Cas posledniho prijateho ACK.
	volatile int32_t lRxTout;		// Mazani Rx bufferu (zbytky) po dobe necinnosti.
	volatile int32_t lResendTime;	// Pro opakovani prenosu pri chybach.
	volatile int32_t lRxLast;		// Cas od posledniho prijmu dat

	volatile int32_t lEnumTime;	// Pro opakovani prenosu pri chybach.
	/*
	ProtocolTimeout(){

	};
	*/
};


#endif	// PROTOCOLTIMEOUT_H_
