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
#include "ProtocolUpperLayer.h"
#include "extmem.h"
#include "extmem_config.h"


class SerialProtocol{
protected:
	ProtocolTimeout *_tout;
	SerialPckt *_spc;
	Protocol<SerialPckt> *_protocol;
	IDStructTypeDef		*_psID;



public:
	ItfStructTypeDef *psItf;
	ProtocolUpperLayer<SerialPckt> *pUpLayer;



    /**
     * Konstruktor tridy
     */
	SerialProtocol(PinName tx, PinName rx, uint32_t uiBaudrate, PinName dir, uint16_t * pusMyShortI, ExtMem *extmem = NULL){
    	_tout = new ProtocolTimeout();								// Nova instance pro timeout
    	_tout->start();												// Pustim timer
    	_spc = new SerialPckt(tx, rx, uiBaudrate, _tout, dir);		// Vytvoreni instance seriove linky se sluzbou pckt

#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
		_protocol = new Protocol<SerialPckt>(_spc, _tout, pusMyShortI, extmem);	// Instance protokolu nad seriovou linkou
#else
		_protocol = new Protocol<SerialPckt>(_spc, _tout, pusMyShortI);			// Instance protokolu nad seriovou linkou
#endif
		psItf = &_protocol->sItf;									// Pointer pro zverejneni interfacu protokolu
		pUpLayer = new ProtocolUpperLayer<SerialPckt>(_protocol);
    };



    /**
     * Uzivatelska funkce pro odesilani dat
     */
    uint8_t SendData(uint8_t * pucData, uint32_t ulLength, uint16_t usShortID){
    	return _protocol->SendData(pucData, ulLength, usShortID);
    }

    /**
     * Callback pro navazani sdileneho device listu
     */
    uint8_t AttachDevList(DeviceList * psDevList){
    	return pUpLayer->attach_dev_list(psDevList);
    }

    /**
     * Callback pro navazani meho sdileneho short ID
     */
    void AttachMyShortId(uint16_t * pusShortId){
    	_protocol->AttachMyShortId(pusShortId);
    }


    /**
     * Navazani uzivatelskych callbacku.
     */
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

    void AttachTxFailed(void (*pfCb)(void)){
    	_protocol->AttachTxFailed(pfCb);
    }



#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
    uint8_t SendBin(uint32_t uiExtpart, uint32_t uiLength, uint16_t usShortID){
    	return _protocol->SendFw(uiExtpart, uiLength, usShortID);
    }
#endif



    /**
     * Externe periodicky volana funkce. Jeji volani zajisti chod protokolu.
     */
    void StateMachine(void){
    	_protocol->StateMachine();	// Nizsi vrstvy protokolu.
		//pUpLayer->state_machine();	// Vyssi nadstavby protokolu.
    }
};




#endif /* SERIALPROTOCOL_H */

