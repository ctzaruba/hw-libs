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
#include "DevList.h"
#include "IntMem.h"
#include "intmem_config.h"
#include "extmem.h"
#include "extmem_config.h"
#include "support_functions.h"



#define	ID_REPEAT_PERIOD	((int32_t)2500)		// Casova zakladna pro opakovani vymeny ID.
#define	ID_REPEAT_ATTEMPT	((uint8_t)5)


#define	ID_EXCHANGE_STEP_1	((uint8_t)50)
#define	ID_EXCHANGE_STEP_2	((uint8_t)51)
#define	ID_EXCHANGE_STEP_3	((uint8_t)52)
#define	ID_EXCHANGE_STEP_4	((uint8_t)53)


extern DigitalOut			ledRed;


// Struktura pro vymenu ID zarizei
typedef struct IDStruct{
	uint32_t	uiRepeatCntr;
	int8_t 		ucLastState;
	int32_t		lTime;
	uint8_t 	pcID[45];
	int16_t		sShortID;
	uint8_t		ucExchangeComplete;

#if defined(TARGET_BYZANCE_YODAG2)
	//FunctionPointerArg1<void, char*> 	pfCallbackNewDevFound;
	Callback<void(char*)> pfCallbackNewDevFound;
#else
	//FunctionPointerArg1<void, int16_t>	connection_change_function_pointer;
	Callback<void(int16_t)> connection_change_function_pointer;
#endif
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

#if defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
		_psBinDev = new BinDevStructTypeDef;
		_psBinDev->uiOffset = 0;
		_psBinDev->uiRewrite = 0;
#endif


		// Inicializace struktury pro vymenu full/short ID
		srand((unsigned int)_protocol->_tout->read_ms() + get_chip_seed());
		_psID->lTime = -ID_REPEAT_PERIOD;	// Zaporny cas -> device pri prvnim pokusu nebude odpocitavat prvni timeout ale jde hned na vec.
		_psID->uiRepeatCntr = 0;
		_psID->ucExchangeComplete = 0;


		// Navazani callbacku, ktere filtruji udalosti na systemove a uzivatelske.
		_protocol->AttachRxFinished(this, &ProtocolUpperLayer::callback_core_rx_finished);
		_protocol->AttachTxFinished(this, &ProtocolUpperLayer::callback_core_tx_finished);
		_protocol->AttachRxLongPart(this, &ProtocolUpperLayer::callback_core_rx_long_data_part);

#if defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
		_intmem->init();
#endif
	};



#if defined(TARGET_BYZANCE_YODAG2)
	/**
	 * Funkce predava pointer na sdileny list zarizeni v Yodovi.
	 * List se sdili napric ruznymi interfacy (rs485/wrls).
	 *
	 * @param Pointer na vytvoreny list.
	 * @return 0 kdyz pointer ok, 1 kdyz pointer byl NULL
	 */

	uint8_t attach_dev_list(DevList * psDevList){
		if(psDevList != NULL){
			this->psDevList = psDevList;
			return 0;
		}
		return 1;
	}

	/**
	 * Funkce pro registraci callbacku, ktery je volan po dokonceni procesu prirazeni short_id
	 * Parametrem volane registrovane funkce je potom full_id
	 */
	void AttachNewDevFound(void (*function)(char *)) {
		_psID->pfCallbackNewDevFound.attach(function);
	}

	/**
	 * Funkce pro registraci callbacku, ktery je volan po dokonceni procesu prirazeni short_id
	 * Parametrem volane registrovane funkce je potom full_id
	 */
	template<typename Tloc>
	void AttachNewDevFound(Tloc *object, void (Tloc::*member)(char *)) {
		_psID->pfCallbackNewDevFound.attach(object, member);
	}
#else
	/**
	 */
	void AttachConnectionChange(void (*function)(int16_t)) {
		_psID->connection_change_function_pointer.attach(function);
	}

	/**
	 */
	template<typename Tloc>
	void AttachConnectionChange(Tloc *object, void (Tloc::*member)(int16_t)) {
		_psID->connection_change_function_pointer.attach(object, member);
	}
#endif


	/**
	 * Stavova masina, ktera se musi periodicky volat.
	 */
	void state_machine(void){
		exchange_id_state_machine();	// Obsluha vymeny short/full ID.
	}




protected:
	Protocol<T>	 		*_protocol;
	IDStructTypeDef		*_psID;
	BinDevStructTypeDef	*_psBinDev;

#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)
	IntMem * _intmem;
#else
	DevList				*psDevList;
#endif



	/**
	 * Hlavni TX finished callback (pro filtrovani systemovych a uziv. callbacku)
	 */
    void callback_core_tx_finished(DataTypes ucType){
    	BUSDBG_UPP("[callback_core_tx_finished] ucType=%d\n", (uint8_t) ucType);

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
				//BUSDBG_UPP("   [TYPE_EXCHANGE_ID]\n");
				break;
			default:
				BUSDBG_UPP("   [UNKNOWN DATA TYPE]\n");
				break;
		}
    }




	/**
	 * Hlavni RX finished callback (pro filtrovani systemovych a uziv. callbacku)
	 */
    void callback_core_rx_finished(DataTypes ucType){
    	BUSDBG_UPP("[callback_core_rx_finished] ucType=%d\n", (uint8_t) ucType);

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
				BUSDBG_UPP("   [UNKNOWN DATA TYPE]\n");
				_protocol->sItf.ucRxFlag = 0;	// Rx flag si smazu sam.
				break;
		}
    }




    /**
	 * Hlavni RX long data PART callback (pro filtrovani systemovych a uziv. callbacku)
	 */
	void callback_core_rx_long_data_part(DataTypes ucType){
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
				BUSDBG_UPP("   [TYPE_EXCHANGE_ID]\n");
				_protocol->sItf.ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
				break;

			default:
				BUSDBG_UPP("   [UNKNOWN DATA TYPE]\n");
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
		uint8_t pucTxBuff[PCKT_SIZE_ALL * 2];

		// Dokud mam vychozi adresu, budu se snazit o vymenu ID znovu a znovu
		if ((_psID->ucExchangeComplete == 1) || (_psID->uiRepeatCntr > ID_REPEAT_ATTEMPT)){
			//BUSDBG_UPP("DeviceExchangeID - Return.\n");
			return;
		}


		// Pokud vyprsel timeout, pokusim se vysilani zopakovat. K periode opakovani davam nahodny cas
		// (pro pripad, ze by dva device byly spolu ve fazi a presne periodicke opakovani by nikam nevedlo).
		if((abs((int32_t)((int32_t)_protocol->_tout->read_ms() - (int32_t)_psID->lTime)) > ((int32_t)ID_REPEAT_PERIOD * _psID->uiRepeatCntr + (rand() % 1000))) != 0){
			BUSDBG_UPP("ID_EXCHANGE_STEP_0\n");

			_psID->lTime = _protocol->_tout->read_ms();	// Zapisu si aktualni cas tohoto odesilaciho pokusu.
			_psID->uiRepeatCntr++;						// Inkrementuji poctiadlo pokusu.

			// Vygeneruju si nahodny cas a pockam.
			uint32_t pom = (((rand() % (16 + 2*_psID->uiRepeatCntr)) + 1) << 7);
			wait_ms(pom);


			get_full_id((char *) _psID->pcID);			// Ziskam svoje full ID.
			pucTxBuff[0] = ID_EXCHANGE_STEP_1;			// Reknu, v jakem jsem stavu.
			strncpy((char *)(pucTxBuff + 1), (char *) _psID->pcID, FULL_ID_LENGTH);	// Ulozim ke stavu kopii Full ID.

			_protocol->clear_rx_pckt_buff();	// Procistim si buffery, abych zacal na cisto.
			_protocol->SendData((uint8_t *)pucTxBuff, FULL_ID_LENGTH + 1, SHORT_ID_YODA, TYPE_EXCHANGE_ID);	// Odeslu data.
			BUSDBG_UPP("Device wait %dms, prave odeslal full ID (%s), addr=%d\n", pom,  _psID->pcID, SHORT_ID_YODA);
		}
#endif
    }



	/**
	 * Funkce pro obsluhu vymeny short ID/full ID. Vola se po dokonceni PRIJMU dat.
	 * Podle stavu _psID->ucState se vykonavaji vetve zavisle na typu zarizeni a stavu procesu vymeny ID.
	 */
		// prekopiruju si prijata data.
	void exchange_id_rx_finished(void){
		uint8_t pucTxBuff[PCKT_SIZE_ALL * 2], pucRxBuff[PCKT_SIZE_ALL * 2], ucRxLen;


		// Prevezmu dorucena data jejich delku.
		ucRxLen = _protocol->sItf.ulRxDataLen < sizeof(pucRxBuff) ? _protocol->sItf.ulRxDataLen : sizeof(pucRxBuff);
		memcpy(pucRxBuff, _protocol->sItf.pucRxData, ucRxLen);

/*if((pucRxBuff[0] == (_psID->ucLastState - 1)) || (pucRxBuff[0] == ID_EXCHANGE_STEP_1)){

}*/

		switch(pucRxBuff[0]){
			// Vykonava YODA: device mu poslal 1. zpravu se svym full ID
			case ID_EXCHANGE_STEP_1:
#if defined(TARGET_BYZANCE_YODAG2)
				BUSDBG_UPP("[YODA] ID_EXCHANGE_STEP_1: Prijato full ID od DEV (%dB).\n", ucRxLen);

				// Prekopiruji si Full ID a pridam koncovaci znak (nulty byte = ID faze enumerace).
				memcpy((void *)_psID->pcID, (const void *)(pucRxBuff + 1), FULL_ID_LENGTH);
				_psID->pcID[FULL_ID_LENGTH ] = '\0';

				// Prihodim device do listu a ziskam short ID.
				_psID->sShortID = psDevList->add_device((char *) _psID->pcID, false, 1);
				BUSDBG_UPP("[YODA] full ID=%s, short ID=0x%04X\n", (char *)_psID->pcID,  (int16_t)_psID->sShortID);

				// Vytvorim odpoved pro device (full + short ID), nulty byte = ID faze enumerace.
				memcpy((char *)(pucTxBuff + 1), (char *)_psID->pcID, FULL_ID_LENGTH);
				pucTxBuff[0] = ID_EXCHANGE_STEP_2;
				pucTxBuff[FULL_ID_LENGTH + 1] = '_';
				pucTxBuff[FULL_ID_LENGTH + 2] = (_psID->sShortID & 0xFF00) >> 8;
				pucTxBuff[FULL_ID_LENGTH + 3] = _psID->sShortID & 0x00FF;
                pucTxBuff[FULL_ID_LENGTH + 4] = '\0';

				Thread::wait(1);	// Bezpecnosti hodnota, bezprostredni vyslani po prijmu muze ohrozit protokol.
				_protocol->SendData((uint8_t *)pucTxBuff, FULL_ID_LENGTH + 4, SHORT_ID_DEV_DEF, TYPE_EXCHANGE_ID);
		#endif
				break;


			// Vykonava Device: Yoda mu poslal full + short ID.
			case ID_EXCHANGE_STEP_2:
#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)
				BUSDBG_UPP("[Device] ID_EXCHANGE_STEP_2\n");

				for(uint8_t i = 0; i < FULL_ID_LENGTH; i++){
					if(_psID->pcID[i] != pucRxBuff[i + 1]){
						BUSDBG_UPP("Nesedi overovane full ID, zahazuju data, i=%d, tj:\n", i);
						BUSDBG_UPP("get=%s, expect=%s\n", _psID->pcID, (pucRxBuff + 1));
						*(_protocol->sItf.psMyShortID) = SHORT_ID_DEV_DEF;	// Nepovedlo se to, vratim vychozi adresu.
						return;
					}
				}

				_psID->sShortID = ((uint16_t)pucRxBuff[FULL_ID_LENGTH + 2] << 8) + (uint16_t)pucRxBuff[FULL_ID_LENGTH + 3];
				*(_protocol->sItf.psMyShortID) = _psID->sShortID;	// Nastavim sam sobe novou adresu

				BUSDBG_UPP("[Device] Received full (%s) + short ID (0x%04X) od Yody, UKLADAM a odesilam zpet (%dB), addr=0x%04X\n", (char *)(pucRxBuff + 1), (uint16_t)_psID->sShortID, _protocol->sItf.ulRxDataLen, SHORT_ID_YODA);



				memcpy((void *)pucTxBuff, (const void *)pucRxBuff, FULL_ID_LENGTH + 4);
				pucTxBuff[0] = ID_EXCHANGE_STEP_3;

				Thread::wait(1);	// Bezpecnosti hodnota, bezprostredni vyslani po prijmu muze ohrozit protokol.
				_protocol->SendData((uint8_t *)pucTxBuff, FULL_ID_LENGTH + 4, SHORT_ID_YODA, TYPE_EXCHANGE_ID);
				break;
#endif


			// Vykonava YODA: Device poslal do Yody full + short ID na kontrolu.
			case ID_EXCHANGE_STEP_3:
#if defined(TARGET_BYZANCE_YODAG2)
				BUSDBG_UPP("[YODA] ID_EXCHANGE_STEP_3\n");

				for(uint8_t i = 0; i < FULL_ID_LENGTH; i++){
					if(_psID->pcID[i] != pucRxBuff[i + 1]){
						BUSDBG_UPP("Nesedi overovane full ID, zahazuju data (!= 1pckt), i=%d, tj:\n", i);
						BUSDBG_UPP("get=%s, expect=%s\n", _psID->pcID, (pucRxBuff + 1));

						psDevList->remove_device((char *) _psID->pcID);	// Odeberu drive pridany device
						return;
					}
				}

				_psID->sShortID = ((uint16_t)pucRxBuff[FULL_ID_LENGTH + 2] << 8) + (uint16_t)pucRxBuff[FULL_ID_LENGTH + 3];
				BUSDBG_UPP("[YODA] Yoda zpetne prijal full + short ID=0x%04X (%dB)\n", (int16_t)_psID->sShortID, ucRxLen);
				BUSDBG_UPP("[YODA] >>> Enemurace uspesne ukoncena.\n");

				// Zavolam callback po dokonceni enumerace
				_psID->pfCallbackNewDevFound.call((char *)_psID->pcID);


				// Odeslu jeste ukoncovaci zpravu do device - obsahuje Short ID device.
				pucTxBuff[0] = ID_EXCHANGE_STEP_4;
				pucTxBuff[1] = (_psID->sShortID & 0xFF00) >> 8;
				pucTxBuff[2] = _psID->sShortID & 0x00FF;
                pucTxBuff[3] = '\0';

				_protocol->SendData((uint8_t *)pucTxBuff, 8, (int16_t)_psID->sShortID, TYPE_EXCHANGE_ID);
#endif
				break;


			// Vykonava Device: Yoda mu poslal ukoncovaci zpravu.
			case ID_EXCHANGE_STEP_4:
#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)

				// Otestuji, jestli Yoda poslal to spravne ID a jestli se to nidke nepomichalo.
				if(((uint16_t)pucRxBuff[1] << 8) + (uint16_t)pucRxBuff[2] == (int16_t)_psID->sShortID){
					// Zavolam callback po dokonceni enumerace device
					_psID->connection_change_function_pointer.call((int16_t)_psID->sShortID);

					BUSDBG_UPP("[DEV] Exchange ID FINISHED (%d/%d), DEVICE NEW SHORT ID=0x%04X\n",  _psID->uiRepeatCntr, ID_REPEAT_ATTEMPT, *(_protocol->sItf.psMyShortID));
					BUSDBG_UPP("[DEV] >>> Enemurace uspesne ukoncena.\n");

					_psID->ucExchangeComplete = 1;
				}else{
					*(_protocol->sItf.psMyShortID) = SHORT_ID_DEV_DEF;	// Nepovedlo se to, vratim vychozi adresu.
					BUSDBG_UPP("[DEV] Step ID_EXCHANGE_STEP_4 failed: 0x%04X, 0x%04X.\n", ((uint16_t)pucRxBuff[1] << 8) + (uint16_t)pucRxBuff[2], (int16_t)_psID->sShortID);
				}
				break;
#endif
			default:
				break;
		}
	}



	/**
	 * Funkce pro obsluhu vymeny short ID/full ID. Vola se po dokonceni VYSILANI dat.
	 */
	void exchange_id_tx_finished(void){
	}




	/**
	 * Funkce pro ukonceni prepisu binarky do pameti device. prepise posledni cast z ram do flash a udela restart.
	 * Yoda toto nevyuziva.
	 * @param Pointer na strukturu s daty k prenosu binarky.
	 */
	void binary_transfer_finished(BinDevStruct *psBD){
		BYZANCE_UNUSED_ARG(psBD);
#if defined(TARGET_BYZANCE_BUSKITG2)|| defined(TARGET_BYZANCE_WRLSKITG2)
		int32_t tmp = 1;

		BUSDBG_UPP("[binary_transfer_finished] zapisuji posledni cast\n");
		_intmem->write_data(INTPART_BACKUP_FIRMWARE, psBD->uiRewrite * ADDR_FLASH_DEVICE_PAGE_SIZE , (void *)psBD->pcPage, psBD->uiOffset - psBD->uiRewrite * ADDR_FLASH_DEVICE_PAGE_SIZE, true);

		// Zapisu flag pro bootlader (prohozeni fw)
		_intmem->write_data(INTPART_CONFIG, INTMEM_OFFSET_NEW_FIRMWARE_SIZE, &tmp, INTMEM_SIZEOF_NEW_FIRMWARE_SIZE);

		BUSDBG_UPP("[binary_transfer_finished] zapis flash flagu\n");
		// Zablikam pred restartem.
		for(uint8_t i = 0; i < 10; i++){
			ledRed = !ledRed;
			Thread::wait(100);
		}
		BUSDBG_UPP("[binary_transfer_finished] restart....\n");
		NVIC_SystemReset();
#endif
	}



	/**
	 * Funkce pro prepisu binarky do pameti device, prepisu se cele stranky.
	 * Yoda toto nevyuziva.
	 * @param Pointer na strukturu s daty k prenosu binarky.
	 */
	void binary_transfer_part(BinDevStruct *psBD){
		BYZANCE_UNUSED_ARG(psBD);
#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)


		BUSDBG_UPP("Received (%dB):\n",  _protocol->sItf.ulRxDataLen);
		/*for(uint32_t i = 0; i < _protocol->sItf.ulRxDataLen; i++){
			BUSDBG_UPP("%c,", _protocol->sItf.pucRxData[i]);
		}
		BUSDBG_UPP("\n");*/


		//BUSDBG_UPP("Last: %c, %c, %c, New: %c, %c, %c\n", *(psBD->pcPage + (psBD->uiOffset - ADDR_FLASH_DEVICE_PAGE_SIZE * psBD->uiRewrite) - 3),*(psBD->pcPage + (psBD->uiOffset - ADDR_FLASH_DEVICE_PAGE_SIZE * psBD->uiRewrite) - 2), *(psBD->pcPage + (psBD->uiOffset - ADDR_FLASH_DEVICE_PAGE_SIZE * psBD->uiRewrite) - 1), *(psBD->pcPage + (psBD->uiOffset - ADDR_FLASH_DEVICE_PAGE_SIZE * psBD->uiRewrite)), _protocol->sItf.pucRxData[0], _protocol->sItf.pucRxData[1], _protocol->sItf.pucRxData[2]);
		memcpy((void*)(psBD->pcPage + (psBD->uiOffset - ADDR_FLASH_DEVICE_PAGE_SIZE * psBD->uiRewrite)), _protocol->sItf.pucRxData, _protocol->sItf.ulRxDataLen);
		psBD->uiOffset += _protocol->sItf.ulRxDataLen;	// Tolik Bytu mam v bufferu


		BUSDBG_UPP("[binary_transfer_part] offset=%d, uiRewrite=%d\n", psBD->uiOffset, psBD->uiRewrite);
		if((psBD->uiRewrite != (psBD->uiOffset / ADDR_FLASH_DEVICE_PAGE_SIZE))){
			psBD->uiRewrite = psBD->uiOffset / ADDR_FLASH_DEVICE_PAGE_SIZE;

			_intmem->write_data(INTPART_BACKUP_FIRMWARE, (psBD->uiRewrite - 1) * ADDR_FLASH_DEVICE_PAGE_SIZE , (void *)psBD->pcPage, ADDR_FLASH_DEVICE_PAGE_SIZE, true);

			// Prekopiruju si zbytek bokem
			memcpy((void*)(psBD->pcPageTemp), (void*)(psBD->pcPage + ADDR_FLASH_DEVICE_PAGE_SIZE), psBD->uiOffset - ADDR_FLASH_DEVICE_PAGE_SIZE * psBD->uiRewrite);

			// Vratim na ZACATEK zpatky do hlavniho bufferu
			memcpy((void*)(psBD->pcPage), (void*)(psBD->pcPageTemp), psBD->uiOffset - ADDR_FLASH_DEVICE_PAGE_SIZE * psBD->uiRewrite);

			BUSDBG_UPP("[binary_transfer_part] start_addr=%d, copy %dB\n", psBD->uiRewrite * ADDR_FLASH_DEVICE_PAGE_SIZE, psBD->uiOffset - ADDR_FLASH_DEVICE_PAGE_SIZE * psBD->uiRewrite);
		}
#endif
	}



};





#endif /* BYZANCE_PROTOCOLUPPERLAYER_H_ */
