/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/*
 * File:   SerialProtocol.h
 * Author: Viktor
 *
 * Created on 24. června 2016, 11:40
 */
#ifndef SERIALPROTOCOL_H
#define SERIALPROTOCOL_H

#include "ProtocolDefinitions.h"
#include "ProtocolTimeout.h"
#include "SerialPckt.h"
#include "Protocol.h"


class SerialProtocol{
protected:
	ProtocolTimeout *_tout;
	SerialPckt *_spc;
	Protocol<SerialPckt> *_protocol;


public:
	ItfStructTypeDef *psItf;

    // Konstruktor tridy
    SerialProtocol(PinName tx, PinName rx, uint32_t uiBaudrate, PinName dir){
    	_tout = new ProtocolTimeout();								// Nova instance pro timeout
    	_tout->start();												// Pustim timer
    	_spc = new SerialPckt(tx, rx, uiBaudrate, _tout, dir);		// Vytvoreni instance seriove linky se sluzbou pckt
#if defined(TARGET_BYZANCE_YODAG2)
		_protocol = new Protocol<SerialPckt>(_spc, _tout, NULL);	// Instance protokolu nad seriovou linkou
#else
		_protocol = new Protocol<SerialPckt>(_spc, _tout);			// Instance protokolu nad seriovou linkou
#endif
		psItf = &_protocol->sItf;									// Pointer pro zverejneni interfacu protokolu
    };


    uint8_t SendData(uint8_t * pucData, uint32_t ulLength, DataTypes ucType = TYPE_USER_DATA){
    	return _protocol->SendData(pucData, ulLength, ucType);
    }

#if defined(TARGET_BYZANCE_YODAG2)
    uint8_t SendBin(uint32_t uiExtpart, uint32_t uiLength){
    	return _protocol->SendFw(uiExtpart, uiLength);
    }
#endif

    void CallbackRxFinished(void (*pfCb)(void)){
    	_protocol->CallbackRxFinished(pfCb);
    }

    void CallbackTxFinished(void (*pfCb)(void)){
    	_protocol->CallbackTxFinished(pfCb);
    }

    void CallbackRxLongData(void (*pfCb)(void)){
    	_protocol->CallbackRxLongData(pfCb);
    }

    void CallbackRxLongPart(void (*pfCb)(void)){
    	_protocol->CallbackRxLongPart(pfCb);
    }

    void CallbackOverFlow(void (*pfCb)(void)){
    	_protocol->CallbackOverFlow(pfCb);
	}


    void StateMachine(void){
    	_protocol->StateMachine();
    }


};



#endif /* SERIALPROTOCOL_H */

