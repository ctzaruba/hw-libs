/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/*
 * File:   SerialPckt.h
 * Author: Viktor
 *
 * Created on 24. června 2016, 11:35
 */

#ifndef SERIALPCKT_H
#define SERIALPCKT_H

#define RS485_RX	(0)
#define RS485_TX	(1)


#include "mbed.h"
#include "ProtocolTimeout.h"
#include "Protocol.h"

// Struktura pro data vyuzivana v ramci jednoho packetu
/* typedef struct PcktStruct{
	uint8_t *pucRxBuff, *pucRxBuffFull;	// Pracovni buffer (ISR do neho sype data) a vyzvedavaci buffer (State machine z neho bere data).
	uint8_t pucRxBuffA[PCKT_SIZE_ALL], pucRxBuffB[PCKT_SIZE_ALL];	// Skutecne buffery pro Rx packetu
	uint8_t pucTxBuff[PCKT_SIZE_ALL];
	uint8_t pucTxBinBuff[BIN_BLOCK_SIZE + 10 ];

	uint8_t pucRxBuffAll[PCKT_BUFF_DEPTH][PCKT_SIZE_ALL];
	uint8_t ucAckEveryN, ucRxAckEveryCntr, ucTxAckEveryCntr;

	uint8_t 	ucRxCntr;		// Pocitadlo prijatych znaku z packetu.
	uint16_t 	uiRxIDLast;		// ID packetu.
	uint8_t 	ucRxIsrFlag;	// Flag pro vyzvednuti noveho pcktu (1 = pckt pripraven k vyzvednuti).
	uint8_t		ucWaitForAck;	// Info ridici prijimani ACK u instance, ktera prave odesla data.
	uint16_t	uiTxID;
}PcktStructTypeDef;	*/





// ROZSIRENA TRIDA Serial embedu

class SerialPckt : public Serial{
protected:
	DigitalOut *_dir;

public:
	PcktStructTypeDef sPckt;
	ProtocolTimeout *pTout;
	uint8_t	ucTxActive;


	// Konstruktor tridy
	SerialPckt(PinName tx, PinName rx, uint32_t uiBaudrate, ProtocolTimeout *tout, PinName dir) : Serial(tx, rx){
		BusDbg.printf("[SerialPckt] Baudrate=%d\n\r", uiBaudrate);
		Serial::baud(uiBaudrate);
		Serial::attach(this, &SerialPckt::ISR);
		pTout = tout;
		_dir = new DigitalOut(dir, RS485_RX); // Pin Rx/Tx pro rs485
	}



	void SendPckt(uint8_t * pcData, uint16_t uiLength) {
	    /*char pucPole[250], pom[40], i;
		//printf("[SendPckt] Funkce tridy \"SerialPckt\" (%d, %d): %s (%d).\n\r", x,y, pcData, uiLength);
		if(ulStop2 == 255){
			BusDbg.printf("---- [RawData] 255\n\r", ulStop);
			return;
		}
		BusDbg.printf("---- [RawData] STOP=%d", ulStop);
		strcpy(pucPole, "---- [RawData] ");
		for(i = 0; i < uiLength; i++){
			sprintf(pom, "0x%02X, ", pcData[i]);
			strcat(pucPole, pom);
		}
		strcat(pucPole, "\n\r");
		BusDbg.printf(pucPole);*/

		_dir->write(RS485_TX);
		for (uint16_t i = 0; i < uiLength; i++){
			Serial::putc((int)pcData[i]);
		}
		wait_us(400);
		_dir->write(RS485_RX);
	}


    void ISR(void){
     	sPckt.pucRxBuff[sPckt.ucRxCntr] =  Serial::getc();  // Vyzvednu a smazu ISR flag

     	if(sPckt.ucRxCntr < (PCKT_SIZE_ALL - 1)){
     		sPckt.ucRxCntr++;
     	}else{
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
     	}

     	pTout->lRxTout = pTout->read_ms();
     }


};


#endif /* SERIALPCKT_H */

