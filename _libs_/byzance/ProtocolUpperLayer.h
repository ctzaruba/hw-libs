/*
 * ProtocolUpperLayer.h
 *
 *  Created on: 11. 7. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLUPPERLAYER_H_
#define BYZANCE_PROTOCOLUPPERLAYER_H_

#include "Protocol.h"
#include "DeviceList.h"

template <class T>
class ProtocolUpperLayer{
public:
	Protocol<T>	 		*_protocol;
	IDStructTypeDef		*_psID;
	DeviceList			*psDevList = NULL;



	// Konstruktor
	ProtocolUpperLayer(Protocol<T>	*_protocol){
		this->_protocol = _protocol;

		_psID = new IDStructTypeDef;

#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
		_psID->ucState = 1;
#else
		_psID->ucState = 0;
#endif
		srand((unsigned int)_protocol->_tout->read_ms() + GetChipSeed());
		_psID->ulLastWait = rand() % 500;
		_psID->ulTime = _protocol->_tout->read_ms();
		_psID->uiRepeatCntr = 0;

		// Navazani callbacku, ktere filtruji udalosti na systemove a uzivatelske
		_protocol->AttachRxFinished(this, &ProtocolUpperLayer::CallbackMainRxFinished);
		_protocol->AttachTxFinished(this, &ProtocolUpperLayer::CallbackMainTxFinished);
	};



	uint8_t AttachDevList(DeviceList * psDevList){
		if(psDevList != NULL){
			this->psDevList = psDevList;
			return 0;
		}
		return 1;
	}


	void StateMachine(void){
		static uint32_t i = 1;

		if((i++ % 4) == 0){
			DeviceExchangeID();
		}
	}




protected:


	void DeviceExchangeID(void){
/*#ifdef UPPERDBG
    	BusDbg.printf((const char*)"[DeviceExchangeID] isConn=%d, repeatCntr=%d, ucState=%d\n\r", _protocol->sItf.ucIsConnected, _psID->uiRepeatCntr, _psID->ucState);
#endif */

		switch(_psID->ucState){
			case 0:		// DEVICE
				if (_psID->uiRepeatCntr > 0){
					//BusDbg.printf("DeviceExchangeID - Return.\n\r");
					return;
				}

				if((abs((int32_t)((int32_t)_protocol->_tout->read_ms() - (int32_t)_psID->ulTime)) > (int32_t)_psID->ulLastWait) != 0){
					uint16_t pom = (rand() % (64 + 4*_psID->uiRepeatCntr)) << 3;
					_psID->ulTime = _protocol->_tout->read_ms();
					if(_psID->uiRepeatCntr < 10){
						_psID->uiRepeatCntr++;
					}

					wait_ms(pom);
					GetChipID((char *)_psID->pcID);	// Ziskam svoje ID.
					_protocol->SendData((uint8_t *)_psID->pcID, strlen((char *)_psID->pcID), TYPE_EXCHANGE_ID);
#ifdef UPPERDBG
					BusDbg.printf("Device wait %dms, prave odeslal full ID (%s)\n\r", pom,  _psID->pcID);
#endif
					}
				break;
		}

    }




    void CallbackMainRxFinished(DataTypes ucType){

#ifdef UPPERDBG
		BusDbg.printf("[CallbackMainRxFinished] ucType=%d, ucState=%d\n\r", (uint8_t) ucType, _psID->ucState);
#endif
		// Podle typu dat rozhodnu o tom, kdo bude osbluhovat prijem dat
    	switch (ucType) {
    		// Bezna data, obsluhu necham na uzivateli (callback + mazani flagu).
			case TYPE_USER_DATA:
				if(_protocol->sItf.pfCallbackRxFinished != NULL){
					_protocol->sItf.pfCallbackRxFinished();
				}
				break;


			// Obsluha pro vymenu ID mezi Yodou a device
			case TYPE_EXCHANGE_ID:
				_protocol->sItf.ucRxFlag = 0;	// Rx flag si smazu sam.

				switch(_psID->ucState){
					case 1:	// YODA
						_psID->ucLen = _protocol->sItf.ulRxDataSize;
						memcpy((char *)_psID->pcID, (char *)_protocol->sItf.pucRxData, _psID->ucLen);

						_psID->pcID[_psID->ucLen + 0] = '_';
						_psID->pcID[_psID->ucLen + 1] = 'I';
						_psID->pcID[_psID->ucLen + 2] = 'D';
						_psID->pcID[_psID->ucLen + 3] = '\0';
						_psID->ucState = 44;

						wait_ms(250);
						_protocol->SendData((uint8_t *)_psID->pcID, _psID->ucLen  + 3, TYPE_EXCHANGE_ID);
#ifdef UPPERDBG
						BusDbg.printf((const char*)"[YODA] Odeslano full + short ID:\n\r%s\n\r\n\r", _psID->pcID);
#endif
						break;


					case 0:	// Device (chytil full + short id od Yody)
#ifdef UPPERDBG
						BusDbg.printf((const char*)"[Device] Received full + short ID od Yody, odesilam zpet (%dB)\n\r%s\n\r", _protocol->sItf.ulRxDataSize, (char *)_protocol->sItf.pucRxData);
#endif

						_psID->ucLen = _protocol->sItf.ulRxDataSize;
						memcpy((char *)_psID->pcID, (char *)_protocol->sItf.pucRxData, _psID->ucLen);

						wait_ms(250);
						_protocol->SendData((uint8_t *)_psID->pcID, _psID->ucLen, TYPE_EXCHANGE_ID);
						break;


					case 44:
#ifdef UPPERDBG
						BusDbg.printf("[YODA] Yoda zpetne prijal full + short ID:\n\r%s (%dB)\n\r", (char *)_protocol->sItf.pucRxData, _protocol->sItf.ulRxDataSize);
#endif
						_psID->ucState = 1;	// Vychozi stav Yoda


						if(psDevList != NULL){
							psDevList->AddNewDev(_protocol->sItf.pucRxData);
						}

						break;
					default:
						break;
				}
				break;
			default:
#ifdef UPPERDBG
				BusDbg.printf("   [UNKNOWN DATA TYPE]\n\r");
#endif
				_protocol->sItf.ucRxFlag = 0;	// Rx flag si smazu sam.
				break;
		}
    }



    void CallbackMainTxFinished(DataTypes ucType){
#ifdef UPPERDBG
		BusDbg.printf("[CallbackMainTxFinished] ucType=%d, ucState=%d\n\r", (uint8_t) ucType, _psID->ucState);
#endif
		// Podle typu dat rozhodnu o tom, kdo bude osbluhovat prijem dat
    	switch (ucType) {
    		// Bezna data, obsluhu necham na uzivateli (callback + mazani flagu).
			case TYPE_USER_DATA:
				if(_protocol->sItf.pfCallbackTxFinished != NULL){
					_protocol->sItf.pfCallbackTxFinished();
				}
				break;

			case TYPE_EXCHANGE_ID:
#ifdef UPPERDBG
				BusDbg.printf("   [TYPE_EXCHANGE_ID]\n\r");
#endif
				break;
			default:
#ifdef UPPERDBG
				BusDbg.printf("   [UNKNOWN DATA TYPE]\n\r");
#endif
				break;
		}
    }
};




#endif /* BYZANCE_PROTOCOLUPPERLAYER_H_ */
