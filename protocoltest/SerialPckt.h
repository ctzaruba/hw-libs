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

class SerialPckt{// : public Serial{

public:
	PinName x, y;

    // Konstruktor tridy

	SerialPckt(PinName tx, PinName rx, int uiBaudrate) {//: Serial(tx, rx){
	//	Serial::baud(uiBaudrate);
	    printf("[SerialPckt] Konstruktor (%d, %d, %d).\n\r", tx, rx, uiBaudrate);
	    x = tx;
	    y = rx;

	}

	void SendPckt(char * pcData, int uiLength) {
	    printf("[SendPckt] Funkce tridy \"SerialPckt\" (%d, %d): %s (%d).\n\r", x,y, pcData, uiLength);
	}

};


#endif /* SERIALPCKT_H */

