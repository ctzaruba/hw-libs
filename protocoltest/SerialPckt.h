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

#include "main.h"


// ROZSIRENA TRIDA Serial embedu

class SerialPckt : public Serial{

public:


	// Konstruktor tridy
	SerialPckt(PinName tx, PinName rx, int uiBaudrate) : Serial(tx, rx){
		Serial::baud(uiBaudrate);
	    //printf("[SerialPckt] Konstruktor (%d, %d, %d).\n\r", tx, rx, uiBaudrate);
	}


	void SendPckt(char * pcData, int uiLength) {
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

		for (uint16_t i = 0; i < uiLength; i++){
			Serial::putc((int)pcData[i]);
		}
	}

};


#endif /* SERIALPCKT_H */

