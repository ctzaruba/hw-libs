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
	SerialProtocol(PinName tx, PinName rx, uint32_t uiBaudrate, PinName dir, uint16_t * pusShortIdRx){
    	_tout = new ProtocolTimeout();								// Nova instance pro timeout
    	_tout->start();												// Pustim timer
    	_spc = new SerialPckt(tx, rx, uiBaudrate, _tout, dir);		// Vytvoreni instance seriove linky se sluzbou pckt

#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
		_protocol = new Protocol<SerialPckt>(_spc, _tout, NULL);	// Instance protokolu nad seriovou linkou
#else
		_protocol = new Protocol<SerialPckt>(_spc, _tout);			// Instance protokolu nad seriovou linkou
#endif
		psItf = &_protocol->sItf;									// Pointer pro zverejneni interfacu protokolu

		psItf->pusShortIdRx = pusShortIdRx;

#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
		psItf->usShortIdTx = SHORT_ID_BROADCAST;
#else
		psItf->usShortIdTx = SHORT_ID_YODA;
#endif
		pUpLayer = new ProtocolUpperLayer<SerialPckt>(_protocol);

    };



    uint8_t AttachDevList(DeviceList * psDevList){
    	return pUpLayer->attach_dev_list(psDevList);
    }


    /**
     * Uzivatelska funkce pro odesilani dat
     */
    uint8_t SendData(uint8_t * pucData, uint32_t ulLength){
    	return _protocol->SendData(pucData, ulLength, TYPE_USER_DATA);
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

#if defined(TARGET_BYZANCE_YODAG2)
    uint8_t SendBin(uint32_t uiExtpart, uint32_t uiLength){
    	return _protocol->SendFw(uiExtpart, uiLength);
    }
#endif



    /**
     * Externe periodicky volana funkce. Jeji volani zajisti chod protokolu.
     */
    void StateMachine(void){
    	_protocol->StateMachine();	// Nizsi vrstvy protokolu.
		pUpLayer->state_machine();	// Vyssi nadstavby protokolu.
    }
};




#endif /* SERIALPROTOCOL_H */

