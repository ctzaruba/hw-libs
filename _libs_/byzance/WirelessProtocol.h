/*
 * WirelessProtocol.h
 *
 *  Created on: 28. 6. 2016
 *      Author: Viktor
 */

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_YODAG2)

#ifndef WIRELESSPROTOCOL_H_
#define WIRELESSPROTOCOL_H_

#include "ProtocolDefinitions.h"
#include "ProtocolTimeout.h"
#include "WirelessPckt.h"
#include "Protocol.h"
#include "ProtocolUpperLayer.h"
#include "ProtocolPlus.h"
#include "extmem.h"
#include "extmem_config.h"


class ExtMem;


class WirelessProtocol{
protected:
	ProtocolTimeout 					*_tout;
	WirelessPckt 						*_wpckt;


public:
	ItfStructTypeDef 					*psItf;
	Protocol<WirelessPckt> 				*_protocol;




	/**
     * Konstruktor tridy.
     *
	 * @param mosi
	 * @param miso
	 * @param sck
	 * @param ce
	 * @param pwr
	 * @param txe
	 * @param dr
	 * @param am
	 * @param cd
	 */
	WirelessProtocol(PinName mosi, PinName miso, PinName sck, PinName csn, PinName ce, PinName pwr, PinName txe, PinName dr, PinName am, PinName cd, int16_t * psMyShortID){
		_tout = new ProtocolTimeout();														// Nova instance pro timeout.
		_tout->start();																		// Pustim timer
		_wpckt = new WirelessPckt(mosi, miso, sck, csn, ce, pwr, txe, dr, am, cd, _tout);	// Vytvoreni instance seriove linky se sluzbou pckt.
		_protocol = new Protocol<WirelessPckt>(_wpckt, _tout, psMyShortID);					// Instance protokolu nad wireless pro YODU.

		psItf = &_protocol->sItf;															// Pointer pro zverejneni interfacu protokolu.

	//	pUpLayer = new ProtocolUpperLayer<WirelessPckt>(_protocol);							// Navazani na vyssi vrstvu protokolu.
	}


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
    	return 0;
    	//return _protocol->SendFw(uiLength, usShortID);
    }


    /**
     * Callback pro navazani sdileneho device listu
     *
     * @param psDevList		Pointer na strukturu s device listem.
     */
   /* uint8_t AttachDevList(DevList * psDevList){
    	//return pUpLayer->attach_dev_list(psDevList);
    	return 0;
    }/*/

	/**
	 * Funkce pro registraci callbacku, ktery je volan po dokonceni procesu prirazeni short_id
	 * Parametrem volane registrovane funkce je potom full_id
	 */
	/*void AttachNewDevFound(void (*function)(char *)) {
		//pUpLayer->AttachNewDevFound(function);
	}*/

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


	// Hlavni callback (pro filtrovani systemovych a uziv. callbacku)
	template<typename Tloc>
	void attach_core_callback_rx_finished(Tloc *object, void (Tloc::*member)(DataTypes)) {
		_protocol->attach_core_callback_rx_finished(object, member);
	}
	template<typename Tloc>
	void attach_core_callback_tx_finished(Tloc *object, void (Tloc::*member)(DataTypes)) {
		_protocol->attach_core_callback_tx_finished(object, member);
	}
	template<typename Tloc>
	void attach_core_callback_tx_long_data(Tloc *object, void (Tloc::*member)(DataTypes)) {
		_protocol->attach_core_callback_tx_long_data(object, member);
	}
	template<typename Tloc>
	void attach_core_callback_tx_long_part(Tloc *object, void (Tloc::*member)(DataTypes)) {
		_protocol->attach_core_callback_tx_long_part(object, member);
	}
	template<typename Tloc>
	void attach_core_callback_overflow(Tloc *object, void (Tloc::*member)(void)) {
		_protocol->attach_core_callback_overflow(object, member);
	}
	template<typename Tloc>
	void attach_core_callback_tx_failed(Tloc *object, void (Tloc::*member)(DataTypes)) {
		_protocol->attach_core_callback_tx_failed(object, member);
	}

    /**
     * Externe periodicky volana funkce. Jeji volani zajisti chod protokolu.
     */
    void StateMachine(void){
    	_protocol->StateMachine();	// Nizsi vrstvy protokolu.
    }

};


#endif /* WIRELESSPROTOCOL_H_ */

#endif
