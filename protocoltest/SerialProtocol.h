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


#include "main.h"



class SerialProtocol /*: public Protocol<SerialPckt>*/{
protected:
	SerialPckt *_spc;
	Protocol<SerialPckt> *_protocl;


public:
	PinName x, y;



    // Konstruktor tridy

	/*SerialProtocol(SerialPckt &sp) : Protocol<SerialPckt>(sp){
	        //printf("[SerialProtocol] Konstruktor (%d, %d, %d).\n\r", tx, rx, uiBaudrate);
	        //x = tx;
	        //y = rx;
	    };*/

    SerialProtocol(PinName tx, PinName rx, int uiBaudrate)  /*:  Protocol<SerialPckt>()*/	{
    	_spc = new SerialPckt(tx, rx, uiBaudrate);
    	//_spc->Init();
    	_protocl = new Protocol<SerialPckt>(_spc);


        //init();
        //_protocl->write();
    };

    uint8_t SendData(uint8_t * pucData, uint32_t ulLength) {
    	Dbg1(1);
    	return _protocl->SendData(pucData, ulLength);
    }

    void xxx(void){

    	_protocl->StateMachine();
    }


};



#endif /* SERIALPROTOCOL_H */

