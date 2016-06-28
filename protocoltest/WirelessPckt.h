/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/*
 * File:   WirelessPckt.h
 * Author: Viktor
 *
 * Created on 28. června 2016, 15:42
 */

#ifndef WIRELESSS_PCKT_H
#define WIRELESSS_PCKT_H

#include "main.h"
#include "Protocol.h"


class WirelessPckt {

public:
	PcktStructTypeDef sPckt;
	ProtocolTimeout *pTout;
	uint8_t	ucTxActive;
	NRF905 *_nrf905;

	void DataReady(NRF905_packet p) {
			if(sPckt.ucRxAckEveryCntr == PCKT_BUFF_DEPTH){
				return;
			}
			sPckt.ucRxAckEveryCntr++;		// Posunu citac bufferu dal.
			sPckt.pucRxBuff = sPckt.pucRxBuffAll[sPckt.ucRxAckEveryCntr];	// Prehodim si pointer na novy buffer.
			sPckt.ucRxCntr = 0;			// Novy buffer zacnu plnit od pocatku.

			// Pokud je prijmuto vsech N packetu, obslouzim je. Nebo pokud jde o ACK, pak staci 1 pck.
			if((sPckt.ucRxAckEveryCntr == sPckt.ucAckEveryN ) || (ucTxActive == 1)){
				sPckt.ucRxIsrFlag = 1;	// Nastavim flag, ze jsou data pripravena ke zpracovani
			}

			pTout->lRxTout = pTout->read_ms();

		}

	// WirelessProtocol(Y17, Y14, Y16, Y15, Y11, Y19, Y08, Y10, Y12, Y18);	// YODA
	WirelessPckt(PinName mosi, PinName miso, PinName sck, PinName csn, PinName ce, PinName pwr, PinName txe, PinName dr, PinName am, PinName cd, ProtocolTimeout *tout ) {
		pTout = tout;
		_nrf905 = new NRF905(mosi, miso, sck, csn, ce, pwr, txe, dr, am, cd);
		_nrf905->attach_DR_interrupt(this, &WirelessPckt::DataReady);
		//_nrf905->attach_DR_interrupt(&WirelessPckt::DataReady);
	}

	void SendPckt(uint8_t * pcData, uint16_t uiLength){
		_nrf905->tx_packet(pcData, (uint32_t)uiLength);
	}

/*
	void DataReady(NRF905_packet p) {
		if(sPckt.ucRxAckEveryCntr == PCKT_BUFF_DEPTH){
			return;
		}
		sPckt.ucRxAckEveryCntr++;		// Posunu citac bufferu dal.
		sPckt.pucRxBuff = sPckt.pucRxBuffAll[sPckt.ucRxAckEveryCntr];	// Prehodim si pointer na novy buffer.
		sPckt.ucRxCntr = 0;			// Novy buffer zacnu plnit od pocatku.

		// Pokud je prijmuto vsech N packetu, obslouzim je. Nebo pokud jde o ACK, pak staci 1 pck.
		if((sPckt.ucRxAckEveryCntr == sPckt.ucAckEveryN ) || (ucTxActive == 1)){
			sPckt.ucRxIsrFlag = 1;	// Nastavim flag, ze jsou data pripravena ke zpracovani
		}

		pTout->lRxTout = pTout->read_ms();

	}*/

};



#endif
