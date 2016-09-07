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
	ProtocolTimeout 				*_tout;
	SerialPckt 						*_spckt;
	uint32_t pokus_casu;





public:
	ItfStructTypeDef 				*psItf;
	//ProtocolUpperLayer<SerialPckt> 	*pUpLayer;
	IDStructTypeDef					*_psID;
	Protocol<SerialPckt> 			*_protocol;

    /**
     * Konstruktor tridy.
     *
	 * @param tx			Tx nozicka
	 * @param rx			Rx nozicka
	 * @param uiBaudrate	Baudova rychlost.
	 * @param dir			Direction pin pro prepinani Rx/Tx u RS485.
	 * @param psMyShortI	Pointer na ShortID daneho zarizeni.
     */
	SerialProtocol(PinName tx, PinName rx, uint32_t uiBaudrate, PinName dir, int16_t * psMyShortID){
		ByzanceLogger::debug("[SerialProtocol] Constructor.\n");

		_tout = new ProtocolTimeout();										// Nova instance pro timeout.
    	_tout->start();														// Pustim timer
    	_spckt = new SerialPckt(tx, rx, uiBaudrate, _tout, dir);			// Vytvoreni instance seriove linky se sluzbou pckt.
		_protocol = new Protocol<SerialPckt>(_spckt, _tout, psMyShortID);	// Instance protokolu nad seriovou linkou.

		psItf = &_protocol->sItf;											// Pointer pro zverejneni interfacu protokolu.
		//pUpLayer = new ProtocolUpperLayer<SerialPckt>(_protocol);			// Navazani na vyssi vrstvu protokolu.

		/*if(_tout == NULL){
			BUSDBG("SerialProtocol: Deb je to null\n");
		}else{
			BUSDBG("SerialProtocol: Deb NENI to null\n");
		}

		BUSDBG("wait\n");
		Thread::wait(10);
		BUSDBG("stop:\n");
		Thread::wait(10);
		_tout->stop();

		Thread::wait(10);
		BUSDBG("SerialProtocol: run = %d\n", _tout->read_ms());
		Thread::wait(20);*/
	};



    /**
     * Uzivatelska funkce pro odesilani dat
     *
   	 * @param pucData 		Pointer na odesilana data (musi byt v pameti po celou dobu odesilani)
	 * @param ulLength 		Delka odesilanych dat.
	 * @param usShortID 	Adresa, kam maji byt data dorucena.
     */
    uint8_t send_data(uint8_t * pucData, uint32_t ulLength, uint16_t usShortID){
    	return _protocol->SendData(pucData, ulLength, usShortID);
    }




	/**
	 * Zajisti odeslani binarky ulozene v externi FLASH pameti Yody do device.
	 * Staci zavolat a fce se o cele postara.
	 *
	 * @param uiLength		Delka binarky v Bytech.
	 * @param usShortID		Short ID device kam ma byt binarka dorucena.
	 */
#if defined(TARGET_BYZANCE_YODAG2)
    uint8_t send_bin(uint32_t uiLength, uint16_t usShortID){
    	return _protocol->SendFw(uiLength, usShortID);
    }


    /**
     * Callback pro navazani sdileneho device listu
     *
     * @param psDevList		Pointer na strukturu s device listem.
     */

    uint8_t AttachDevList(DevList * psDevList){
    	//return pUpLayer->attach_dev_list(psDevList);
    }

	/**
	 * Funkce pro registraci callbacku, ktery je volan po dokonceni procesu prirazeni short_id
	 * Parametrem volane registrovane funkce je potom full_id
	 */
	void AttachNewDevFound(void (*function)(char *)) {
	//	pUpLayer->AttachNewDevFound(function);
	}

	/**
	 * Funkce pro registraci callbacku, ktery je volan po dokonceni procesu prirazeni short_id
	 * Parametrem volane registrovane funkce je potom full_id
	 */
	template<typename Tloc>
	void AttachNewDevFound(Tloc *object, void (Tloc::*member)(char *)) {
		//pUpLayer->AttachNewDevFound(object, member);
	}

    void AttachExtMem(ExtMem **extmem){
    	_protocol->AttachExtMem(extmem);
    }
#else
	/**
	 * Funkce pro registraci callbacku, ktery je volan po dokonceni procesu prirazeni short_id
	 * Parametrem volane registrovane funkce je potom full_id
	 */
	void AttachConnectionChange(void (*function)(int16_t)) {
		pUpLayer->AttachConnectionChange(function);
	}

	/**
	 * Funkce pro registraci callbacku, ktery je volan po dokonceni procesu prirazeni short_id
	 * Parametrem volane registrovane funkce je potom full_id
	 */
	template<typename Tloc>
	void AttachConnectionChange(Tloc *object, void (Tloc::*member)(int16_t)) {
		pUpLayer->AttachConnectionChange(object, member);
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



	// Hlavni callback (pro filtrovani systemovych a uziv. callbacku)
	template<typename Tloc>
	void attach_core_callback_rx_finished(Tloc *object, void (Tloc::*member)(void)) {
		_protocol->attach_core_callback_rx_finished(object, member);
	}



    /**
     * Externe periodicky volana funkce. Jeji volani zajisti chod protokolu.
     */
    void StateMachine(void){
    	_protocol->StateMachine();	// Nizsi vrstvy protokolu.
		//pUpLayer->state_machine();	// Vyssi nadstavby protokolu.
    }
};




#endif /* SERIALPROTOCOL_H */

