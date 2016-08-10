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


class ExtMem;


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
	SerialProtocol(PinName tx, PinName rx, uint32_t uiBaudrate, PinName dir, int16_t * psMyShortI){
    	_tout = new ProtocolTimeout();								// Nova instance pro timeout
    	_tout->start();												// Pustim timer
    	_spc = new SerialPckt(tx, rx, uiBaudrate, _tout, dir);		// Vytvoreni instance seriove linky se sluzbou pckt
		_protocol = new Protocol<SerialPckt>(_spc, _tout, psMyShortI);	// Instance protokolu nad seriovou linkou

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
#if defined(TARGET_BYZANCE_YODAG2)
    uint8_t AttachDevList(DevList * psDevList){
    	return pUpLayer->attach_dev_list(psDevList);
    }

	/**
	 * Funkce pro registraci callbacku, ktery je volan po dokonceni procesu prirazeni ShortID
	 */
	template<typename Tloc>
	void AttachNewDevFound(Tloc *object, void (Tloc::*member)(char *)) {
		pUpLayer->AttachNewDevFound(object, member);
	}
#endif
    /**
     * Callback pro navazani meho sdileneho short ID
     */
    void AttachMyShortId(int16_t * psShortId){
    	_protocol->AttachMyShortId(psShortId);
    }


#if defined(TARGET_BYZANCE_YODAG2)
    void AttachExtMem(ExtMem **extmem){
    	_protocol->AttachExtMem(extmem);
    }
#endif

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



#if defined(TARGET_BYZANCE_YODAG2)
    uint8_t SendBin(uint32_t uiLength, uint16_t usShortID){
    	return _protocol->SendFw(uiLength, usShortID);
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

