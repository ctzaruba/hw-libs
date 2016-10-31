/*
 * File:   WirelessPckt.h
 * Author: Viktor
 *
 * Created on 28. června 2016, 15:42
 */

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_YODAG2)

#ifndef WIRELESSS_PCKT_H
#define WIRELESSS_PCKT_H

#include "ProtocolTimeout.h"
#include "nrf905_mbed.h"
#include "ProtocolPckt.h"
#include "ProtocolBase.h"
#include "ProtocolBasePckt.h"


class WirelessPckt {
protected:
	ProtocolBasePckt 			_uBasePckt;

public:
	NRF905 						*_nrf905;
	//PcktStructTypeDef 			sPckt;
	ProtocolTimeout 			*pTout;
	volatile uint8_t			ucTxActive, ucState;
	BasePcktUnionTypeDef		pu_base_pckt;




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
	 * @param tout			Pointer na instanci rozsireneho casovace.
	 */
	WirelessPckt(PinName mosi, PinName miso, PinName sck, PinName csn, PinName ce, PinName pwr, PinName txe, PinName dr, PinName am, PinName cd, ProtocolTimeout *tout) {
		pTout = tout;
		_nrf905 = new NRF905(mosi, miso, sck, csn, ce, pwr, txe, dr, am, cd);
		_nrf905->attach_DR_interrupt(this, &WirelessPckt::data_ready);

		//char pole[50];
		//sprintf(pole, (const char *) "Pokus o vyslani.\n");
		//_nrf905->tx_packet((uint8_t *)pole, strlen(pole));
	}



	/**
	 * Funkce pro odesilani dat (packetu) pres dane rozhrani.
	 *
	 * @param pcData	Pointer na data (Byty), ktera maji byt odeslana.
	 * @param uiLength	Delka odesilanych dat (v Bytech)
	 */
	void send_pckt(uint8_t * pcData, uint16_t uiLength){
		_nrf905->tx_packet(pcData, (uint32_t)uiLength);
	}


	void clear_isr_buffer(void){
	}


	/**
	 * Vyzvednu si data z bezdratu, vytvorim z nich pckt a ten predam dale.
	 *
	 * @param p		Struktura s prijatym pcketem.
	 */
	void data_ready(NRF905_packet p) {
		//BUSDBG_PCKT("WRLS packet received (%d, %d, len=%dB)\n\r   Data:", sPckt.usRxAckEveryCntr, sPckt.usAckEveryN, p.len);
		memcpy((void *) pu_base_pckt.all, (const void *) p.data, PCKT_SIZE_ALL);
		//sPckt.NewBuffPtrISR->add(&pu_base_pckt);

		//fixme dodelat zase navazani protokolu na dalsi veci
		/*pTout->lRxTout = pTout->read_ms();
		pTout->lRxLast = pTout->lRxTout;
		pTout->lEnumTime = pTout->lRxTout;*/
	}
};

#endif

#endif
