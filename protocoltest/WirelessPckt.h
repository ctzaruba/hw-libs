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

#include "Protocol.h"
#include "main.h"

extern DigitalOut 		red;		//  F411RE - LED2 green = PA_5
extern DigitalOut 		green;
extern DigitalOut 		sys;



class WirelessPckt {

public:
	PcktStructTypeDef sPckt;
	ProtocolTimeout *pTout;
	uint8_t	ucTxActive;
	NRF905 *_nrf905;



	// WirelessProtocol(Y17, Y14, Y16, Y15, Y11, Y19, Y08, Y10, Y12, Y18);	// YODA
	WirelessPckt(PinName mosi, PinName miso, PinName sck, PinName csn, PinName ce, PinName pwr, PinName txe, PinName dr, PinName am, PinName cd, ProtocolTimeout *tout ) {
		pTout = tout;
		_nrf905 = new NRF905(mosi, miso, sck, csn, ce, pwr, txe, dr, am, cd);
		_nrf905->attach_DR_interrupt(this, &WirelessPckt::DataReady);


		/*sPckt.ucRxIsrFlag = 0;
		ucTxActive = 0;
		sPckt.pucRxBuff = sPckt.pucRxBuffA;
		sPckt.ucRxCntr = 0;

		sPckt.ucWaitForAck = 0;
		sPckt.ucAckEveryN = PCKT_ACK_EVERY;
		sPckt.ucRxAckEveryCntr = 0;
		sPckt.ucTxAckEveryCntr = 0;
		sPckt.pucRxBuff = sPckt.pucRxBuffAll[0];*/

		//BusDbg.printf((const char*)"WRLS attached\n\r");
		green = 1;
	}


	void DataReady(NRF905_packet p) {
		//BusDbg.printf("WRLS packet received (%d, %d, len=%dB)\n\r   Data:", sPckt.ucRxAckEveryCntr, sPckt.ucAckEveryN, p.len);

		// Prekopiruju data
		// TODO memcpy pouzit
		for(uint32_t i = 0; i < p.len; i++){
			//BusDbg.printf("0x%02X, ", p.data[i]);
			sPckt.pucRxBuff[i] = p.data[i];
		}
		//BusDbg.printf("\n\d");

		if(sPckt.ucRxAckEveryCntr == PCKT_BUFF_DEPTH){
			return;
		}
		sPckt.ucRxAckEveryCntr++;		// Posunu citac bufferu dal.
		sPckt.pucRxBuff = sPckt.pucRxBuffAll[sPckt.ucRxAckEveryCntr];	// Prehodim si pointer na novy buffer.
		sPckt.ucRxCntr = 0;			// Novy buffer zacnu plnit od pocatku.

		// Pokud je prijmuto vsech N packetu, obslouzim je. Nebo pokud jde o ACK, pak staci 1 pck.
		if((sPckt.ucRxAckEveryCntr == sPckt.ucAckEveryN ) || (ucTxActive == 1)){
			sPckt.ucRxIsrFlag = 1;	// Nastavim flag, ze jsou data pripravena ke zpracovani
			//BusDbg.printf("WRLS packets ready.\n\r");
		}

		pTout->lRxTout = pTout->read_ms();

	}


	void SendPckt(uint8_t * pcData, uint16_t uiLength){
		/*BusDbg.printf("WRLS packet send (len=%dB)\n\r   Data:", uiLength);

		for(uint32_t i = 0; i < uiLength; i++){
			BusDbg.printf("0x%02X, ", pcData[i]);
		}
		BusDbg.printf("\n\d");*/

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
