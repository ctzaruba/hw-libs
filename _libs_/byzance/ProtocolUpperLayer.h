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


#define ID_YODA_STEP_1		((uint8_t)101)
#define ID_YODA_STEP_2		((uint8_t)102)

#define ID_DEV_STEP_1		((uint8_t)0)



// Struktura pro vymenu ID zarizei
typedef struct IDStruct{
	uint8_t 	ucState;
	uint16_t	uiRepeatCntr;
	uint32_t	ulTime;
	uint32_t	ulLastWait;
	uint8_t 	pcID[45];
	uint8_t		ucLen;
	uint32_t	ulRepeatTime;
}IDStructTypeDef;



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
		_psID->ucState = ID_YODA_STEP_1;
#else
		_psID->ucState = ID_DEV_STEP_1;
#endif
		srand((unsigned int)_protocol->_tout->read_ms() + GetChipSeed());
		_psID->ulLastWait = rand() % 500;
		_psID->ulTime = _protocol->_tout->read_ms();
		_psID->ulRepeatTime = _psID->ulTime;
		_psID->uiRepeatCntr = 0;

		// Navazani callbacku, ktere filtruji udalosti na systemove a uzivatelske
		_protocol->AttachRxFinished(this, &ProtocolUpperLayer::callback_main_rx_finished);
		_protocol->AttachTxFinished(this, &ProtocolUpperLayer::callback_main_tx_finished);
	};



	uint8_t attach_dev_list(DeviceList * psDevList){
		if(psDevList != NULL){
			this->psDevList = psDevList;
			return 0;
		}
		return 1;
	}


	void state_machine(void){
		static uint32_t i = 1;

		if((i++ % 4) == 0){
			device_exchange_id();
		}
	}




protected:


	void device_exchange_id(void){
/*#ifdef UPPERDBG
    	BusDbg.printf((const char*)"[DeviceExchangeID] isConn=%d, repeatCntr=%d, ucState=%d\n\r", _protocol->sItf.ucIsConnected, _psID->uiRepeatCntr, _psID->ucState);
#endif */



		switch(_psID->ucState){
			case ID_DEV_STEP_1:	// Vykonava device

				/*if(*(_protocol->sItf.pusMyShortID) != SHORT_ID_BROADCAST){
					return;
				}*/

				/*if((abs((int32_t)((int32_t)_protocol->_tout->read_ms() - (int32_t)_psID->ulRepeatTime)) > (int32_t)1000) == 0){
					return;
				}
				_psID->ulRepeatTime = _protocol->_tout->read_ms();

*/

				if ((_psID->uiRepeatCntr > 0)){
					//BusDbg.printf("DeviceExchangeID - Return.\n\r");
					return;
				}

				if((abs((int32_t)((int32_t)_protocol->_tout->read_ms() - (int32_t)_psID->ulTime)) > (int32_t)_psID->ulLastWait) != 0){
					uint16_t pom = (rand() % (64 + 6*_psID->uiRepeatCntr)) << 5;
					_psID->ulTime = _protocol->_tout->read_ms();
					if(_psID->uiRepeatCntr < 10){
						_psID->uiRepeatCntr++;
					}

					wait_ms(pom);
					GetChipID((char *)_psID->pcID);	// Ziskam svoje ID.
					_protocol->SendData((uint8_t *)_psID->pcID, strlen((char *)_psID->pcID), SHORT_ID_YODA, TYPE_EXCHANGE_ID);
#ifdef UPPERDBG
					BusDbg.printf("Device wait %dms, prave odeslal full ID (%s), addr=%d\n\r", pom,  _psID->pcID, SHORT_ID_YODA);
#endif
				}
				break;
		}

    }




	/**
	 * Hlavni callback (pro filtrovani systemovych a uziv. callbacku)
	 */
    void callback_main_rx_finished(DataTypes ucType){
    	int32_t lShortID;

#ifdef UPPERDBG
		BusDbg.printf("[CallbackMainRxFinished] ucType=%d, ucState=%d\n\r", (uint8_t) ucType, _psID->ucState);
#endif
		// Podle typu dat rozhodnu o tom, kdo bude osbluhovat prijem dat
    	switch (ucType) {
    		// Bezna data, obsluhu necham na uzivateli (callback + mazani flagu).
			case TYPE_USER_DATA: case TYPE_BINARY:
				if(_protocol->sItf.pfCallbackRxFinished != NULL){
					_protocol->sItf.pfCallbackRxFinished();
				}
				break;


			// Obsluha pro vymenu ID mezi Yodou a device
			case TYPE_EXCHANGE_ID:
				_protocol->sItf.ucRxFlag = 0;	// Rx flag si smazu sam.

				switch(_psID->ucState){
					case ID_YODA_STEP_1:	// Vykonava YODA
						_psID->ucLen = _protocol->sItf.ulRxDataSize;
						memcpy((char *)_psID->pcID, (char *)_protocol->sItf.pucRxData, _psID->ucLen);

						// vytvorim si nove short ID
						lShortID = psDevList->create_new_short_id();
						if(lShortID == -1){
#ifdef UPPERDBG
							BusDbg.printf("[callback_main_rx_finished] TYPE_EXCHANGE_ID - neuspesne vygenrovane short ID, zarizeni nepridano\n\r");
#endif
							return;
						}

						// Vytvorim odpoved pro device (full + short ID).
						_psID->pcID[_psID->ucLen + 0] = '_';
						_psID->pcID[_psID->ucLen + 1] = (lShortID & 0xFF00) >> 8;
						_psID->pcID[_psID->ucLen + 2] = lShortID & 0x00FF;
						_psID->pcID[_psID->ucLen + 3] = '\0';
						_psID->ucState = ID_YODA_STEP_2;

						wait_ms(1);
						_protocol->SendData((uint8_t *)_psID->pcID, _psID->ucLen  + 3, SHORT_ID_BROADCAST, TYPE_EXCHANGE_ID);
						_protocol->ClearRxPcktBuff();


						#ifdef UPPERDBG
						BusDbg.printf((const char*)"[YODA] Odeslano full (%s) + short ID (%d), addr=%d\n\r", _psID->pcID, lShortID, SHORT_ID_BROADCAST);
#endif
						break;


					case ID_DEV_STEP_1:	// Vykonava Device (chytil full + short id od Yody)
						lShortID = ((uint16_t)_protocol->sItf.pucRxData[25] << 8) + (uint16_t)_protocol->sItf.pucRxData[26];
						*(_protocol->sItf.pusMyShortID) = lShortID;	// Nastavim sam sobe novou adresu

#ifdef UPPERDBG
						BusDbg.printf((const char*)"[Device] Received full (%s) + short ID (%d) od Yody, UKLADAM a odesilam zpet (%dB), addr=%d\n\r",
								(char *)_protocol->sItf.pucRxData, lShortID, _protocol->sItf.ulRxDataSize, SHORT_ID_YODA);
#endif

						_psID->ucLen = _protocol->sItf.ulRxDataSize;
						memcpy((char *)_psID->pcID, (char *)_protocol->sItf.pucRxData, _psID->ucLen);

						wait_ms(1);
						_protocol->SendData((uint8_t *)_psID->pcID, _psID->ucLen, SHORT_ID_YODA, TYPE_EXCHANGE_ID);
						_protocol->ClearRxPcktBuff();

						break;


					case ID_YODA_STEP_2:	// Vykonava YODA
						for(uint8_t i = 0; i < 24; i++){
							if(_psID->pcID[i] != _protocol->sItf.pucRxData[i]){
#ifdef UPPERDBG
						BusDbg.printf("[ID_YODA_STEP_2] Nesedi overovane full ID, zahazuju data (!= 1pckt), i=%d\n\r", i);
#endif
								return;
							}
						}

						lShortID = ((uint16_t)_protocol->sItf.pucRxData[25] << 8) + (uint16_t)_protocol->sItf.pucRxData[26];
#ifdef UPPERDBG
						BusDbg.printf("[YODA] Yoda zpetne prijal full + short ID=%d (%dB)\n\r", lShortID, _protocol->sItf.ulRxDataSize);
#endif

						// Pridani zarizeni do device listu
						if(psDevList != NULL){
							psDevList->add_new_device(_protocol->sItf.pucRxData, lShortID);
						}

						_psID->ucState = ID_YODA_STEP_1;	// Vychozi stav Yoda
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


	/**
	 * Hlavni callback (pro filtrovani systemovych a uziv. callbacku)
	 */
    void callback_main_tx_finished(DataTypes ucType){
#ifdef UPPERDBG
		BusDbg.printf("[CallbackMainTxFinished] ucType=%d, ucState=%d\n\r", (uint8_t) ucType, _psID->ucState);
#endif
		// Podle typu dat rozhodnu o tom, kdo bude osbluhovat prijem dat
    	switch (ucType) {
    		// Bezna data, obsluhu necham na uzivateli (callback + mazani flagu).
			case TYPE_USER_DATA: case TYPE_BINARY:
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
