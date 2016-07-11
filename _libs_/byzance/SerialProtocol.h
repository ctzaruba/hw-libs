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

#include "ProtocolDefinitions.h"
#include "ProtocolTimeout.h"
#include "SerialPckt.h"
#include "Protocol.h"


class SerialProtocol{
protected:
	ProtocolTimeout *_tout;
	SerialPckt *_spc;
	Protocol<SerialPckt> *_protocol;
	volatile IDStructTypeDef		sID;
	volatile uint8_t pcID[45];
	volatile uint8_t	ucLen;


public:
	volatile ItfStructTypeDef *psItf;



    // Konstruktor tridy
    SerialProtocol(PinName tx, PinName rx, uint32_t uiBaudrate, PinName dir){
    	_tout = new ProtocolTimeout();								// Nova instance pro timeout
    	_tout->start();												// Pustim timer
    	_spc = new SerialPckt(tx, rx, uiBaudrate, _tout, dir);		// Vytvoreni instance seriove linky se sluzbou pckt
#if defined(TARGET_BYZANCE_YODAG2)
		_protocol = new Protocol<SerialPckt>(_spc, _tout, NULL);	// Instance protokolu nad seriovou linkou
#else
		_protocol = new Protocol<SerialPckt>(_spc, _tout);			// Instance protokolu nad seriovou linkou
#endif
		psItf = &_protocol->sItf;									// Pointer pro zverejneni interfacu protokolu

		psItf->ucPom = 0;



#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
		sID.ucState = 1;
#else
		sID.ucState = 0;
#endif
		srand((unsigned int)_tout->read_ms());
		sID.ulLastWait = rand() % 500;
		sID.ulTime = _tout->read_ms();
		sID.uiRepeatCntr = 0;

		_protocol->AttachRxFinished(this, &SerialProtocol::CallbackMainRxFinished);

    };






    uint8_t SendData(uint8_t * pucData, uint32_t ulLength, DataTypes ucType = TYPE_USER_DATA){
    	return _protocol->SendData(pucData, ulLength, ucType);
    }

#if defined(TARGET_BYZANCE_YODAG2)
    uint8_t SendBin(uint32_t uiExtpart, uint32_t uiLength){
    	return _protocol->SendFw(uiExtpart, uiLength);
    }
#endif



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





    void StateMachine(void){
    	static uint8_t i =1;
    	static uint8_t j =1;
    	uint8_t pcID[50];

    	_protocol->StateMachine();

    	if((i % 4) == 0){
    		DeviceExchangeID();
    	}
    	i++;



    	/*if((j % 6) == 0){
    		BusDbg.printf((const char*)"Pojd kontrola=%d", psItf->ucPom);
    		if(psItf->ucPom == 1){
				#ifdef SDBG
				BusDbg.printf((const char*)"[YODA] Odeslano full + short ID:\n\r%s\n\r\n\r", pcID);
				#endif
    			SendData(pcID, ucLen  + 3, TYPE_EXCHANGE_ID);
    			psItf->ucPom = 0;
    		}
    	}
    	j++;*/
    }





    void CallbackMainRxFinished(DataTypes ucType){

#ifdef SDBG
		BusDbg.printf("[CallbackMainRxFinished] ucType=%d, ucState=%d\n\r", (uint8_t) ucType, sID.ucState);
#endif

    	switch (ucType) {
			case TYPE_USER_DATA:
				if(psItf->pfCallbackRxFinished != NULL){
					psItf->pfCallbackRxFinished();
				}

				break;


			case TYPE_EXCHANGE_ID:
				psItf->ucRxFlag = 0;

				switch(sID.ucState){
					case 1:	// YODA
						ucLen = psItf->ulRxDataSize;
						strcpy((char *)psItf->pucRxData, "POKUS_POKUS_POKUS");
						memcpy((char *)pcID, (char *)psItf->pucRxData, ucLen);

						pcID[ucLen + 0] = '_';
						pcID[ucLen + 1] = 'A';
						pcID[ucLen + 2] = 'B';
						pcID[ucLen + 3] = '\0';

						//todo zaregistrovat si full id a short id

						//SendData(pcID, ucLen  + 3, TYPE_EXCHANGE_ID);
						psItf->ucPom = 1;
						sID.ucState = 44;
#ifdef SDBG
						BusDbg.printf((const char*)"[YODA] Pojd=%d, ucState=%d\n\r", psItf->ucPom, sID.ucState);
#endif
			    		if(psItf->ucPom == 1){
							#ifdef SDBG
							BusDbg.printf((const char*)"[YODA] Odeslano full + short ID:\n\r%s\n\r\n\r", pcID);
							#endif
							wait_ms(550);
			    			SendData((uint8_t *)pcID, ucLen  + 3, TYPE_EXCHANGE_ID);
			    			psItf->ucPom = 0;
			    		}


						break;

					case 0:	// Device (chyta full + short id od yody)
						BusDbg.printf((const char*)"[Device] chyta full + short id od yody, posila mu to pro kontrolu zpet (%dB)\n\r%s\n\r", psItf->ulRxDataSize, (char *)psItf->pucRxData);

						ucLen = psItf->ulRxDataSize;
						memcpy((char *)pcID, (char *)psItf->pucRxData, ucLen);

						wait_ms(550);
						SendData((uint8_t *)pcID, ucLen, TYPE_EXCHANGE_ID);

						break;
					case 44:

						BusDbg.printf("YODA - Hrusky a jablka.\n\r\n\r");
						break;
					default:
						break;
				}


				BusDbg.printf((const char*)"[YODA] Pojd=%d, ucState=%d (B)\n\r", psItf->ucPom, sID.ucState);


				break;
			default:
				break;
		}
    	BusDbg.printf((const char*)"[YODA] Pojd=%d, ucState=%d (C)\n\r", psItf->ucPom, sID.ucState);

    }




    void DeviceExchangeID(void){
    	//static uint8_t pcID[50];

#ifdef SDBG_STATE_MACHINE
 		BusDbg.printf((const char*)"[DeviceExchangeID] isConn=%d, repeatCntr=%d, ucState=%d\n\r", psItf->ucIsConnected, sID.uiRepeatCntr, sID.ucState);
 #endif

 		// Spojeni navazano, nemam co resit.
		/*if(psItf->ucIsConnected == 1){
			return;
		}*/


		switch(sID.ucState){
			case 0:		// DEVICE

				if (sID.uiRepeatCntr > 0){
					BusDbg.printf("DeviceExchangeID - Return.\n\r");
						return;
					}

				if((abs((int32_t)((int32_t)_tout->read_ms() - (int32_t)sID.ulTime)) > (int32_t)sID.ulLastWait) != 0){
					uint16_t pom = rand() % (500 + 100*sID.uiRepeatCntr) + 1500;
					sID.ulTime = _tout->read_ms();
					sID.uiRepeatCntr++;

					wait_ms(pom);
					GetChipID((char *)pcID);	// Ziskam svoje ID.
					SendData((uint8_t *)pcID, strlen((char *)pcID), TYPE_EXCHANGE_ID);
					BusDbg.printf("Cekal jsem %dms a odeslal svoje full ID (%s)\n\r", pom,  pcID);
				}
				break;

			case 44:

				BusDbg.printf("YODA - Hrusky a jablka.\n\r");

				/*if(psItf->ucPom == 1){
					#ifdef SDBG
					BusDbg.printf((const char*)"[YODA] Odeslano full + short ID:\n\r%s\n\r\n\r", pcID);
					#endif
					SendData(pcID, ucLen  + 3, TYPE_EXCHANGE_ID);
					psItf->ucPom = 70;
				}else{
					BusDbg.printf((const char*)"neproslo");
				}*/

				break;
			case 2:
				break;
		}

    }


};




#endif /* SERIALPROTOCOL_H */

