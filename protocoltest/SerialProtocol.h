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

#include "main.h"
//#include "SerialPckt.h"

class SerialProtocol /*: public Protocol<SerialPckt>*/{
protected:
	SerialPckt *_spc;
	Protocol<SerialPckt> *_protocl;
	ProtocolTimeout *_tout;

public:
	ItfStructTypeDef *psItf;


    // Konstruktor tridy
    SerialProtocol(PinName tx, PinName rx, int uiBaudrate){
    	_tout = new ProtocolTimeout();
    	_tout->start();
    	_spc = new SerialPckt(tx, rx, uiBaudrate, _tout);
    	_protocl = new Protocol<SerialPckt>(_spc, _tout);
    	psItf = &_protocl->sItf;
    };


    uint8_t SendData(uint8_t * pucData, uint32_t ulLength){
    	return _protocl->SendData(pucData, ulLength);
    }



    void CallbackRxFinished(void (*pfCb)(void)){
    	_protocl->CallbackRxFinished(pfCb);
    }

    void CallbackTxFinished(void (*pfCb)(void)){
    	_protocl->CallbackTxFinished(pfCb);
    }

    void CallbackRxLongData(void (*pfCb)(void)){
    	_protocl->CallbackRxLongData(pfCb);
    }

    void CallbackRxLongPart(void (*pfCb)(void)){
    	_protocl->CallbackRxLongPart(pfCb);
    }

    void CallbackOverFlow(void (*pfCb)(void)){
    	_protocl->CallbackOverFlow(pfCb);
	}


    void xxx(void){
    	_protocl->StateMachine();
    }


};



#endif /* SERIALPROTOCOL_H */

