/*
 * WirelessProtocol.h
 *
 *  Created on: 28. 6. 2016
 *      Author: Viktor
 */

#ifndef WIRELESSPROTOCOL_H_
#define WIRELESSPROTOCOL_H_

#include "mbed.h"
#include "rtos.h"
//#include <Timer.h>

#include "ProtocolTimeout.h"
#include "WirelessPckt.h"
#include "Protocol.h"

class WirelessProtocol{
protected:
	ProtocolTimeout *_tout;
	//WirelessPckt *_wpc;
	Protocol<WirelessPckt> *_protocol;

public:
	ItfStructTypeDef *psItf;
	WirelessPckt *_wpc = NULL;

	WirelessProtocol(PinName mosi, PinName miso, PinName sck, PinName csn, PinName ce, PinName pwr, PinName txe, PinName dr, PinName am, PinName cd, uint16_t * pusMyShortI){
		_tout = new ProtocolTimeout();	// Nova instance pro timeout
		_tout->start();					// Pustim timer
		_wpc = new WirelessPckt(mosi, miso, sck, csn, ce, pwr, txe, dr, am, cd, _tout);	// Vytvoreni instance seriove linky se sluzbou pckt

#if defined(TARGET_BYZANCE_YODAG2)
		_protocol = new Protocol<WirelessPckt>(_wpc, _tout, pusMyShortI, NULL);	// Instance protokolu nad wireless pro YODU
#else
		_protocol = new Protocol<WirelessPckt>(_wpc, _tout, pusMyShortI);	// Instance protokolu nad wireless
#endif
		psItf = &_protocol->sItf;	// Pointer pro zverejneni interfacu protokolu
	}



	uint8_t SendData(uint8_t * pucData, uint32_t ulLength, DataTypes ucType = TYPE_USER_DATA){
		return _protocol->SendData(pucData, ulLength, ucType);
	}


	void AttachRxFinished(void (*pfCb)(void)){
		_protocol->AttachRxFinished(pfCb);
	}

	void AttachTxFinished(void (*pfCb)(void)){
		_protocol->AttachTxFinished(pfCb);
	}

	void AttachRxLongData(void (*pfCb)(void)){
		_protocol->AttachRxLongData(pfCb);
	}

	void AttachRxLongPart(void (*pfCb)(void)){
		_protocol->AttachRxLongPart(pfCb);
	}

	void AttachOverFlow(void (*pfCb)(void)){
		_protocol->AttachOverFlow(pfCb);
	}


	void StateMachine(void){
		_protocol->StateMachine();
	}



};


#endif /* WIRELESSPROTOCOL_H_ */
