/*
 * ProtocolUpperLayer.h
 *
 *  Created on: 11. 7. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLUPPERLAYER_H_
#define BYZANCE_PROTOCOLUPPERLAYER_H_


#include "byzance.h"
#include "Protocol.h"
#include "DeviceList.h"
#include "IntMem.h"
#include "intmem_config.h"
#include "extmem.h"
#include "extmem_config.h"



#define ID_YODA_STEP_1		((uint8_t)101)
#define ID_YODA_STEP_2		((uint8_t)102)

#define ID_DEV_STEP_1		((uint8_t)1)
#define ID_DEV_STEP_2		((uint8_t)2)

#define	ID_REPEAT_PERIOD	((int32_t)5000)		// Casova zakladna pro opakovani vymeny ID.
#define	ID_REPEAT_ATTEMPT	((uint8_t)5)


extern DigitalOut		ledRed;
extern DigitalOut		ledGreen;
extern DigitalOut		ledSys;


// Struktura pro vymenu ID zarizei
typedef struct IDStruct{
	uint8_t 	ucState;
	uint16_t	uiRepeatCntr;
	int32_t		lTime;
	uint8_t 	pcID[45];
	uint8_t		ucLen;
	uint8_t		ucExchangeComplete;
}IDStructTypeDef;


typedef struct BinDevStruct{
	uint8_t pcPage[ADDR_FLASH_DEVICE_PAGE_SIZE + DATA_RX_SIZE_BUFF + 10];	// Pagesize + velikost Rx bufferu + rezerva
	uint8_t pcPageTemp[DATA_RX_SIZE_BUFF + 10];
	uint32_t uiOffset;
	uint32_t uiRewrite;
}BinDevStructTypeDef;



template <class T>
class ProtocolUpperLayer{

public:

	// Konstruktor
	ProtocolUpperLayer(Protocol<T>	*_protocol){
		this->_protocol = _protocol;
		_psID = new IDStructTypeDef;

#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
		#define ID_STATE_DEFAULT ID_YODA_STEP_1
		_psID->ucState = ID_YODA_STEP_1;

#else
		#define ID_STATE_DEFAULT ID_DEV_STEP_1
		_psID->ucState = ID_DEV_STEP_1;
		_psBinDev = new BinDevStructTypeDef;
		_psBinDev->uiOffset = 0;
		_psBinDev->uiRewrite = 0;
#endif


		// Inicializace struktury pro vymenu full/short ID
		srand((unsigned int)_protocol->_tout->read_ms() + GetChipSeed());
		_psID->lTime = -ID_REPEAT_PERIOD;	// Zaporny cas -> device pri prvnim pokusu nebude odpocitavat prvni timeout ale jde hned na vec.
		_psID->uiRepeatCntr = 0;
		_psID->ucExchangeComplete = 0;


		// Navazani callbacku, ktere filtruji udalosti na systemove a uzivatelske.
		_protocol->AttachRxFinished(this, &ProtocolUpperLayer::callback_main_rx_finished);
		_protocol->AttachTxFinished(this, &ProtocolUpperLayer::callback_main_tx_finished);
		_protocol->AttachRxLongPart(this, &ProtocolUpperLayer::callback_main_rx_long_data_part);

#if defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER) || 	defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER)
		_intmem->init();
#endif
	};




	/**
	 * Funkce predava pointer na sdileny list zarizeni v Yodovi.
	 * List se sdili napric ruznymi interfacy (rs485/wrls).
	 *
	 * @param Pointer na vytvoreny list.
	 * @return 0 kdyz pointer ok, 1 kdyz pointer byl NULL
	 */
	uint8_t attach_dev_list(DeviceList * psDevList){
		if(psDevList != NULL){
			this->psDevList = psDevList;
			return 0;
		}
		return 1;
	}


	/**
	 * Stavova masina, ktera se musi periodicky volat.
	 */
	void state_machine(void){
		exchange_id_state_machine();	// Obsluha vymeny short/full ID.
	}




protected:
	Protocol<T>	 		*_protocol;
	IDStructTypeDef		*_psID;
	DeviceList			*psDevList;
	BinDevStructTypeDef	*_psBinDev;

#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)
	IntMem * _intmem;
#endif



	/**
	 * Hlavni TX finished callback (pro filtrovani systemovych a uziv. callbacku)
	 */
    void callback_main_tx_finished(DataTypes ucType){
    	BUSDBG_UPP("[CallbackMainTxFinished] ucType=%d, ucState=%d\n\r", (uint8_t) ucType, _psID->ucState);

		// Podle typu dat rozhodnu o tom, kdo bude osbluhovat prijem dat
    	switch (ucType) {
    		// Bezna data, obsluhu necham na uzivateli (callback + mazani flagu).
			case TYPE_USER_DATA: case TYPE_BINARY:
				if(_protocol->sItf.pfCallbackTxFinished != NULL){
					_protocol->sItf.pfCallbackTxFinished();
				}
				break;

			case TYPE_EXCHANGE_ID:
				exchange_id_tx_finished();
				//BUSDBG_UPP("   [TYPE_EXCHANGE_ID]\n\r");
				break;
			default:
				BUSDBG_UPP("   [UNKNOWN DATA TYPE]\n\r");
				break;
		}
    }




	/**
	 * Hlavni RX finished callback (pro filtrovani systemovych a uziv. callbacku)
	 */
    void callback_main_rx_finished(DataTypes ucType){
    	BUSDBG_UPP("[CallbackMainRxFinished] ucType=%d, ucState=%d\n\r", (uint8_t) ucType, _psID->ucState);

		// Podle typu dat rozhodnu o tom, kdo bude osbluhovat prijem dat
    	switch (ucType) {
    		// Bezna data, obsluhu necham na uzivateli (callback + mazani flagu).
			case TYPE_USER_DATA:
				if(_protocol->sItf.pfCallbackRxFinished != NULL){
					_protocol->sItf.pfCallbackRxFinished();
				}
				break;

			case TYPE_BINARY:
				binary_transfer_part(_psBinDev);
				binary_transfer_finished(_psBinDev);
				_protocol->sItf.ucRxFlag = 0;	// Rx flag si smazu sam.
				break;

			case TYPE_EXCHANGE_ID:
				exchange_id_rx_finished();
				_protocol->sItf.ucRxFlag = 0;	// Rx flag si smazu sam.
				break;

			default:
				BUSDBG_UPP("   [UNKNOWN DATA TYPE]\n\r");
				_protocol->sItf.ucRxFlag = 0;	// Rx flag si smazu sam.
				break;
		}
    }




    /**
	 * Hlavni RX long data PART callback (pro filtrovani systemovych a uziv. callbacku)
	 */
	void callback_main_rx_long_data_part(DataTypes ucType){
		// Podle typu dat rozhodnu o tom, kdo bude osbluhovat prijem dat
		switch (ucType) {
			// Bezna data, obsluhu necham na uzivateli.
			case TYPE_USER_DATA:
				if(_protocol->sItf.pfCallbackRxLongPart != NULL){
					_protocol->sItf.pfCallbackRxLongPart();
				}
				break;

			case TYPE_BINARY:
				binary_transfer_part(_psBinDev);
				_protocol->sItf.ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
				break;

			case TYPE_EXCHANGE_ID:
				BUSDBG_UPP("   [TYPE_EXCHANGE_ID]\n\r");
				_protocol->sItf.ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
				break;

			default:
				BUSDBG_UPP("   [UNKNOWN DATA TYPE]\n\r");
				_protocol->sItf.ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
				break;
		}
	}







	/**
	 * Funkce pro obsluhu vymeny short ID/full ID. Hlavni fce stavoveho automatu.
	 * Disponuje ji pouze zarizeni typu device, ptz ony inicializuji vymenu ID (sami se nahlasi po pripojeni do napajeni).
	 */
	void exchange_id_state_machine(void){
#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)
		//BUSDBG_UPP("[DeviceExchangeID] isConn=%d, repeatCntr=%d, ucState=%d\n\r", _protocol->sItf.ucIsConnected, _psID->uiRepeatCntr, _psID->ucState);

		// Dokud mam vychozi adresu, budu se snazit o vymenu ID znovu a znovu
		if ((_psID->ucExchangeComplete == 1) || (_psID->uiRepeatCntr > ID_REPEAT_ATTEMPT)){
			//BUSDBG_UPP("DeviceExchangeID - Return.\n\r");
			return;
		}


		// Pokud vyprsel timeout, pokusim se vysilani zopakovat. K periode opakovani davam nahodny cas
		// (pro pripad, ze by dva device byly spolu ve fazi a presne periodicke opakovani by nikam nevedlo).
		if((abs((int32_t)((int32_t)_protocol->_tout->read_ms() - (int32_t)_psID->lTime)) > ((int32_t)ID_REPEAT_PERIOD * _psID->uiRepeatCntr + (rand() % 100))) != 0){
			_psID->lTime = _protocol->_tout->read_ms();	// Zapisu si aktualni cas tohoto odesilaciho pokusu.
			_psID->uiRepeatCntr++;	// Inkrementuji poctiadlo pokusu.

			// Vygeneruju si nahodny cas a pockam.
			uint16_t pom = 100 + (rand() % (64 + 6*_psID->uiRepeatCntr)) << 4;
			wait_ms(pom);

			// Ziskam svoje full ID a poslu ho.
			GetChipID((char *)_psID->pcID);
			_protocol->SendData((uint8_t *)_psID->pcID, strlen((char *)_psID->pcID), SHORT_ID_YODA, TYPE_EXCHANGE_ID);
			BUSDBG_UPP("Device wait %dms, prave odeslal full ID (%s), addr=%d\n\r", pom,  _psID->pcID, SHORT_ID_YODA);
		}
#endif
    }



	/**
	 * Funkce pro obsluhu vymeny short ID/full ID. Vola se po dokonceni PRIJMU dat.
	 * Podle stavu _psID->ucState se vykonavaji vetve zavisle na typu zarizeni a stavu procesu vymeny ID.
	 */
	void exchange_id_rx_finished(void){
    	int32_t lShortID;

		switch(_psID->ucState){
			case ID_YODA_STEP_1:	// Vykonava YODA
				_psID->ucLen = _protocol->sItf.ulRxDataSize;
				memcpy((char *)_psID->pcID, (char *)_protocol->sItf.pucRxData, _psID->ucLen);

				// vytvorim si nove short ID
				lShortID = psDevList->create_new_short_id();
				if(lShortID == -1){
					BUSDBG_UPP("[callback_main_rx_finished] TYPE_EXCHANGE_ID - neuspesne vygenrovane short ID, zarizeni nepridano\n\r");
					return;
				}

				// Vytvorim odpoved pro device (full + short ID).
				_psID->pcID[_psID->ucLen + 0] = '_';
				_psID->pcID[_psID->ucLen + 1] = (lShortID & 0xFF00) >> 8;
				_psID->pcID[_psID->ucLen + 2] = lShortID & 0x00FF;
				_psID->pcID[_psID->ucLen + 3] = '\0';
				_psID->ucState = ID_YODA_STEP_2;

				Thread::wait(1);	// Bezpecnosti hodnota, bezprostredni vyslani po prijmu muze ohrozit protokol.
				_protocol->SendData((uint8_t *)_psID->pcID, _psID->ucLen  + 3, SHORT_ID_BROADCAST, TYPE_EXCHANGE_ID);

				BUSDBG_UPP("[YODA] Odeslano full (%s) + short ID (%d), addr=%d\n\r", _psID->pcID, lShortID, SHORT_ID_BROADCAST);
				BUSDBG("[YODA] TIMEOUT tesne po odeslani %d - %d >  %d, abs(%d).\n\r", (int32_t)_protocol->_tout->read_ms(),  (int32_t)_protocol->_tout->lLastAck, (int32_t)TIMEOUT_TX_REPEAT_DELAY, abs((int32_t)((int32_t)_protocol->_tout->read_ms() - (int32_t)_protocol->_tout->lLastAck)));
				break;


			case ID_DEV_STEP_1:	// Vykonava Device (chytil full + short id od Yody)
				lShortID = ((uint16_t)_protocol->sItf.pucRxData[25] << 8) + (uint16_t)_protocol->sItf.pucRxData[26];
				*(_protocol->sItf.pusMyShortID) = lShortID;	// Nastavim sam sobe novou adresu

				BUSDBG_UPP("[Device] Received full (%s) + short ID (%d) od Yody, UKLADAM a odesilam zpet (%dB), addr=%d\n\r", (char *)_protocol->sItf.pucRxData, lShortID, _protocol->sItf.ulRxDataSize, SHORT_ID_YODA);


				_psID->ucLen = _protocol->sItf.ulRxDataSize;
				memcpy((char *)_psID->pcID, (char *)_protocol->sItf.pucRxData, _psID->ucLen);

				Thread::wait(1);	// Bezpecnosti hodnota, bezprostredni vyslani po prijmu muze ohrozit protokol.
				_protocol->SendData((uint8_t *)_psID->pcID, _psID->ucLen, SHORT_ID_YODA, TYPE_EXCHANGE_ID);
				_psID->ucState = ID_DEV_STEP_2;
				break;


			case ID_YODA_STEP_2:	// Vykonava YODA
				for(uint8_t i = 0; i < 24; i++){
					if(_psID->pcID[i] != _protocol->sItf.pucRxData[i]){
						BUSDBG_UPP("[ID_YODA_STEP_2] Nesedi overovane full ID, zahazuju data (!= 1pckt), i=%d\n\r", i);
						return;
					}
				}

				lShortID = ((uint16_t)_protocol->sItf.pucRxData[25] << 8) + (uint16_t)_protocol->sItf.pucRxData[26];
				BUSDBG_UPP("[YODA] Yoda zpetne prijal full + short ID=%d (%dB)\n\r", lShortID, _protocol->sItf.ulRxDataSize);

				// Pridani zarizeni do device listu
				if(psDevList != NULL){
					psDevList->add_new_device(_protocol->sItf.pucRxData, lShortID, EXTDEV_STATUS_AVAILABLE);
				}

				_psID->ucState = ID_YODA_STEP_1;	// Vychozi stav Yoda
				break;
			default:
				break;
		}

	}



	/**
	 * Funkce pro obsluhu vymeny short ID/full ID. Vola se po dokonceni VYSILANI dat.
	 */
	void exchange_id_tx_finished(void){
		switch(_psID->ucState){
			case ID_DEV_STEP_2:	// Vykonava YODA
				BUSDBG_UPP("[DEV] Exchange ID FINISHED (%d/%d), DEVICE NEW SHORT ID=%d\n\r",  _psID->uiRepeatCntr, ID_REPEAT_ATTEMPT, *(_protocol->sItf.pusMyShortID));
				_psID->ucExchangeComplete = 1;
				break;
			default:
				break;
		}
	}



	/**
	 * Funkce pro ukonceni prepisu binarky do pameti device. prepise posledni cast z ram do flash a udela restart.
	 * Yoda toto nevyuziva.
	 * @param Pointer na strukturu s daty k prenosu binarky.
	 */
	void binary_transfer_finished(BinDevStruct *psBD){
#if defined(TARGET_BYZANCE_BUSKITG2)|| defined(TARGET_BYZANCE_WRLSKITG2)
		int32_t tmp = 1;

		BUSDBG_UPP("[binary_transfer_finished] zapisuji posledni cast\n\r");
		_intmem->write_data(INTPART_BACKUP_FIRMWARE, psBD->uiRewrite * ADDR_FLASH_DEVICE_PAGE_SIZE , (void *)psBD->pcPage, psBD->uiOffset - psBD->uiRewrite * ADDR_FLASH_DEVICE_PAGE_SIZE, true);

		// Zapisu flag pro bootlader (prohozeni fw)
		_intmem->write_data(INTPART_CONFIG, INTMEM_OFFSET_NEW_FIRMWARE_SIZE, &tmp, INTMEM_SIZEOF_NEW_FIRMWARE_SIZE);

		// Zablikam pred restartem.
		for(uint8_t i = 0; i < 10; i++){
			ledRed = !ledRed;
			Thread::wait(100);
		}
		NVIC_SystemReset();
#endif
	}



	/**
	 * Funkce pro prepisu binarky do pameti device, prepisu se cele stranky.
	 * Yoda toto nevyuziva.
	 * @param Pointer na strukturu s daty k prenosu binarky.
	 */
	void binary_transfer_part(BinDevStruct *psBD){
#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)


		BUSDBG_UPP("Received (%dB):\n\r",  _protocol->sItf.ulRxDataSize);
		/*for(uint32_t i = 0; i < _protocol->sItf.ulRxDataSize; i++){
			BUSDBG_UPP("%c,", _protocol->sItf.pucRxData[i]);
		}
		BUSDBG_UPP("\n\r");*/


		//BUSDBG_UPP("Last: %c, %c, %c, New: %c, %c, %c\n\r", *(psBD->pcPage + (psBD->uiOffset - ADDR_FLASH_DEVICE_PAGE_SIZE * psBD->uiRewrite) - 3),*(psBD->pcPage + (psBD->uiOffset - ADDR_FLASH_DEVICE_PAGE_SIZE * psBD->uiRewrite) - 2), *(psBD->pcPage + (psBD->uiOffset - ADDR_FLASH_DEVICE_PAGE_SIZE * psBD->uiRewrite) - 1), *(psBD->pcPage + (psBD->uiOffset - ADDR_FLASH_DEVICE_PAGE_SIZE * psBD->uiRewrite)), _protocol->sItf.pucRxData[0], _protocol->sItf.pucRxData[1], _protocol->sItf.pucRxData[2]);
		memcpy((void*)(psBD->pcPage + (psBD->uiOffset - ADDR_FLASH_DEVICE_PAGE_SIZE * psBD->uiRewrite)), _protocol->sItf.pucRxData, _protocol->sItf.ulRxDataSize);
		psBD->uiOffset += _protocol->sItf.ulRxDataSize;	// Tolik Bytu mam v bufferu


		BUSDBG_UPP("[binary_transfer_part] offset=%d, uiRewrite=%d\n\r", psBD->uiOffset, psBD->uiRewrite);
		if((psBD->uiRewrite != (psBD->uiOffset / ADDR_FLASH_DEVICE_PAGE_SIZE))){
			psBD->uiRewrite = psBD->uiOffset / ADDR_FLASH_DEVICE_PAGE_SIZE;

			_intmem->write_data(INTPART_BACKUP_FIRMWARE, (psBD->uiRewrite - 1) * ADDR_FLASH_DEVICE_PAGE_SIZE , (void *)psBD->pcPage, ADDR_FLASH_DEVICE_PAGE_SIZE, true);

			// Prekopiruju si zbytek bokem
			memcpy((void*)(psBD->pcPageTemp), (void*)(psBD->pcPage + ADDR_FLASH_DEVICE_PAGE_SIZE), psBD->uiOffset - ADDR_FLASH_DEVICE_PAGE_SIZE * psBD->uiRewrite);

			// Vratim na ZACATEK zpatky do hlavniho bufferu
			memcpy((void*)(psBD->pcPage), (void*)(psBD->pcPageTemp), psBD->uiOffset - ADDR_FLASH_DEVICE_PAGE_SIZE * psBD->uiRewrite);

			BUSDBG_UPP("[binary_transfer_part] start_addr=%d, copy %dB\n\r", psBD->uiRewrite * ADDR_FLASH_DEVICE_PAGE_SIZE, psBD->uiOffset - ADDR_FLASH_DEVICE_PAGE_SIZE * psBD->uiRewrite);
		}
#endif
	}



};





#endif /* BYZANCE_PROTOCOLUPPERLAYER_H_ */
