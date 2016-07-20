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
#include "ProtocolDefinitions.h"
#include "ProtocolTimeout.h"
#include "Protocol.h"

extern DigitalOut 		red;


// ROZSIRENA TRIDA Serial embedu
class SerialPckt : public Serial{
protected:
	DigitalOut *_dir;
	uint8_t ucChar;


public:
	PcktStructTypeDef sPckt;
	ProtocolTimeout *pTout;
	volatile uint8_t	ucTxActive;


	// Konstruktor tridy
	SerialPckt(PinName tx, PinName rx, uint32_t uiBaudrate, ProtocolTimeout *tout, PinName dir) : Serial(tx, rx){
		Serial::baud(uiBaudrate);
		Serial::attach(this, &SerialPckt::ISR);
		pTout = tout;
		_dir = new DigitalOut(dir, RS485_RX); // Pin Rx/Tx pro rs485

		sPckt.ucHwIsrEnable = 1;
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
    	red = 1;

    	ucChar =  Serial::getc();  // Vyzvednu a tim smazu HW ISR flag


    	// Muzu prijimat dalsi znaky? Nebo cekam jsem visilac a cekam ACK?
    	if((sPckt.ucHwIsrEnable == 1) || (ucTxActive == 1)){

    		//BUSDBG("i=%d,", sPckt.ucRxCntr);
    		// Vyzvednu znak.
			sPckt.pucRxBuff[sPckt.ucRxCntr] = ucChar;

			// Posunu se odalsi znak, nebo inkrementuji pckt rx buffer
			if(sPckt.ucRxCntr < (PCKT_SIZE_ALL - 1)){
				sPckt.ucRxCntr++;
			}else{
				/*if((sPckt.ucRxAckEveryCntr == PCKT_BUFF_DEPTH) || (sPckt.ucRxIsrFlag == 1)){
					red = 0;
					return;
				}*/

				sPckt.ucRxAckEveryCntr++;		// Posunu citac bufferu dal.

				// Pokud je prijmuto vsech N packetu, obslouzim je. Nebo pokud jde o ACK, pak staci 1 pck.
				if((sPckt.ucRxAckEveryCntr == sPckt.ucAckEveryN ) || (ucTxActive == 1)){
					sPckt.ucHwIsrEnable = 0;
					sPckt.ucRxIsrFlag = 1;	// Nastavim flag, ze jsou data pripravena ke zpracovani
				}else{
					sPckt.pucRxBuff = sPckt.pucRxBuffAll[sPckt.ucRxAckEveryCntr];	// Prehodim si pointer na novy buffer.
					sPckt.ucRxCntr = 0;			// Novy buffer zacnu plnit od pocatku.
				}
			}

			pTout->lRxTout = pTout->read_ms();
     	}
		red = 0;

     }



};


#endif /* SERIALPCKT_H */

