/*
 * ProtocolPlus.h
 *
 *  Created on: 6. 9. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLPLUS_H_
#define BYZANCE_PROTOCOLPLUS_H_

#include "DevList.h"
#include "byzance.h"
#include "ProtocolDefinitions.h"
#include "ProtocolBase.h"
#include "IntMem.h"
#include "intmem_config.h"
#include "error_codes.h"

#define	ENUM_PART_CHECK			0
#define ODMITNOU_ENUMERACI		1


#define	ID_REPEAT_PERIOD	((int32_t)1200)		// Casova zakladna pro opakovani vymeny ID.
#define	ID_REPEAT_ATTEMPT	((uint8_t)18)


#define	ID_EXCHANGE_STEP_1	((uint8_t)0)
#define	ID_EXCHANGE_STEP_2	((uint8_t)1)
#define	ID_EXCHANGE_STEP_3	((uint8_t)2)
#define	ID_EXCHANGE_STEP_4	((uint8_t)3)




#define	PLUS_TYPE_USER			(0)
#define	PLUS_TYPE_ENUM			(1)
#define	PLUS_TYPE_BIN			(2)





// Struktura pro prenos binarky na DEVICE
typedef struct BinDevStruct{
	uint32_t 							uiRewrite;
	uint8_t 							pcPage[ADDR_FLASH_DEVICE_PAGE_SIZE + DATA_RX_SIZE_BUFF + 10];	// Pagesize + velikost Rx bufferu + rezerva
	uint8_t 							pcPageTemp[DATA_RX_SIZE_BUFF + 10];
	uint32_t							uiOffset;
	uint32_t							uiAllSize;
	Callback<void(uint8_t, uint32_t)> 	_sender_callback_binary_transfered;
	uint8_t 							transfer_in_progress;
	int32_t								last_data_rewrite_time;
}BinDevStructTypeDef;


// Struktura pro prenos binarky na YODA
typedef struct BinYodaStruct{
	int16_t 							updated_dev_short_id;	// Short ID updatavoaneho device
	bool								updated_failed;			// jestli update v prubehu selhal, zapisu true
}BinYodaStructTypeDef;


// Struktura pro vymenu ID zarizei
typedef struct IDStruct{
	uint32_t							uiRepeatCntr;
	int8_t 								ucLastState;
	int32_t								lTime;
	int32_t								lTimeEnum;
	int32_t 							lTimeTempShortId;
	uint8_t 							pcID[45];
	int16_t								sShortID;
	volatile uint8_t					temp_short_id_valid;
	volatile uint8_t					ucExchangeComplete;
	volatile uint8_t					uc_yoda_send_last_msg;
	volatile uint8_t					uc_yoda_nechci_enumeraci;

	volatile uint8_t					uc_device_part;
	volatile uint8_t					uc_yoda_part;

#if defined(TARGET_BYZANCE_YODAG2)
	Callback<void(char*)> 				_sender_callback_new_device_found;
#else
	Callback<void(int16_t)> 			_sender_callback_connection_change;
#endif
}IDStructTypeDef;



// Union hlavicky transferu.
typedef union TransferHeadStruct{
    struct {

    } item;
    uint32_t  all;
}TransferHeadStructTypeDef;



// Hlavni union v ramci teto vrstvy.
typedef union TransferAllStruct{
    struct {
    	uint32_t bCRC:             		8;				// CRC soucet - // fixme musi byt prvni, aby byl prvni v all poli
		uint32_t bType:           		4;				// Typ dat v prenosu.
		uint32_t bLen:			  		20;				// Delka dat
		uint8_t 						data[DATA_RX_SIZE_BUFF - 4]; 	// Minus jedna je za velikost polozek vyse.
	} item;
    uint8_t  							all[DATA_RX_SIZE_BUFF];
}TransferAllStructTypeDef;


// Hlavni union pro reseni enumerace.
typedef union EnumerationStruct{
	struct{
		uint8_t type:					4;		// Typ enumerace (do budoucna pro re-enumeraci atp).
		uint8_t step:					4;		// Krok enumeracniho procesu.
		int16_t 						short_id;
		uint8_t 						full_id[FULL_ID_LENGTH + 1];	// Znak navi pro terminacni nulu.
	} item;
    uint8_t  							all[32];	// Ma to 32B cele, rika GCC.
}EnumerationStructTypeDef;


typedef struct WorkEnumStruct{
	int16_t								short_id;
	uint8_t 							full_id[25];
}WorkEnumStructTypeDef;



// Obecne stavy enumerace.
enum ENUM_EX_ID_STATE : uint8_t{
	ENUM_STATE_FINISHED = 0,
	ENUM_STATE_PROGRESS,
	ENUM_STATE_NONE
};


// Nevyjssi obecne stavy teto vrstvy.
enum ENUM_PLUS_STATES : uint8_t{
	PLUS_STATE_READY = 0, 		// Volno, nevysila ani neprijima.
	PLUS_STATE_BUSY_TX,			// Obsazeno vysilanim.
	PLUS_STATE_BUSY_RX			// Obsazeno prijmem.
};



template <class W>
class ProtocolPlus{

protected:
	W 										*_bus = NULL;
	/*BinDevStructTypeDef						*_p_bin_dev = NULL;				// Pouziva se jen na Device.
	BinYodaStructTypeDef					*_p_bin_yoda = NULL;			// Pouziva se jen na Yoda.
	IDStructTypeDef							*_psID = NULL;*/
	ItfEnum_TypeDef							_my_itf;

    Callback<void(int16_t)> 				_sender_callback_rx_finished;
    Callback<void(void)> 					_sender_callback_tx_finished;
    Callback<void(uint8_t)> 				_sender_callback_overflow;
    Callback<void(uint8_t, bool, int16_t)> 	_sender_callback_tx_failed;

/////////////////////////////////////////////////////
    // NOVE

    TransferAllStructTypeDef		plus_transfer;
    ENUM_PLUS_STATES				plus_state;


    bool							plus_send;
    int16_t							plus_send_short_id;
    TransferAllStructTypeDef*		plus_send_tranfer;
    uint16_t						plus_send_cntr;
    bool							plus_send_multiple;
	bool							plus_send_need_ack;

    uint8_t							enum_state;
    WorkEnumStructTypeDef			enum_data;		// Lokalni pamet pro rizeni enumerace.




/*#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)
	IntMem 					* _int_mem = NULL;
#endif*/



#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)
	/**
	 * Obsluha Yodou vynuceneho zacatku enumeracniho procesu na device.
	 */
	void exchange_id_force_process(void){
	/*	PROT_PLUS("[exchange_id_force] entered\n");

		if(get_received_data_len() > EXCHANGE_ID_FORCE_TEXT_LEN){
			PROT_PLUS("[exchange_id_force] Prilis dlouha data, ma to byt %dB (%d, %s).\n", EXCHANGE_ID_FORCE_TEXT_LEN, get_received_data_len(), (char *) get_received_data());
			return;
		}

		// Provedu kontrolu packetu
		if(strncmp((char *)get_received_data(), EXCHANGE_ID_FORCE_TEXT, EXCHANGE_ID_FORCE_TEXT_LEN) != 0){
			PROT_PLUS("[exchange_id_force] Neplatny obsah pcktu (%s).\n", (char *) get_received_data());
			return;
		}


		// Pcktu pro vynuceni enuemrace dojde vice v davce rychle za sebou (kvuli chybam pri prenosu)
		// Timto si osetrim, abych neenumoroval na kazdy pckt.
		if(abs((int32_t)((int32_t)_bus->template _protocol->get_timeout_ms() - _psID->lTimeEnum)) < (int32_t)1000){
			PROT_PLUS("[exchange_id_force] Enumerace prilis brzo, return (%d, %d).\n", _bus->template _protocol->get_timeout_ms(), _psID->lTimeEnum);
			return;
		}


		// Pripravim promenne na Device
		*(_bus->template get_base()->get_my_short_id()) = SHORT_ID_DEV_DEF;
		_psID->ucExchangeComplete = 0;
		_psID->uiRepeatCntr = 0;
		_psID->lTime = -ID_REPEAT_PERIOD;	// Zaporny cas -> device pri prvnim pokusu nebude odpocitavat prvni timeout ale jde hned na vec.
		_psID->lTimeEnum = _bus->template _protocol->get_timeout_ms();
		PROT_PLUS("[exchange_id_force] Exit\n");*/
	}
#endif



public:
	IO_BASE_LVL(DigitalOut 			*iobaselvl;)


	// Konstruktor
	ProtocolPlus(W *bus, ItfEnum_TypeDef my_itf){
		_bus = bus;
		_my_itf = my_itf;


		plus_state = PLUS_STATE_READY;
		plus_send = false;

		// Init hodnot pro enuemraci
		enum_state = ENUM_STATE_NONE;

		_bus->attach_base_callback_tx_finished(this, &ProtocolPlus::plus_core_callback_tx_finished);
		_bus->attach_base_callback_rx_finished(this, &ProtocolPlus::plus_core_callback_rx_finished);
		_bus->attach_base_callback_overflow(this, &ProtocolPlus::plus_core_callback_overflow);
		_bus->attach_base_callback_tx_failed(this, &ProtocolPlus::plus_core_callback_tx_failed);


		/*_psID = new IDStructTypeDef;

		_bus->attach_core_callback_rx_finished(this, &ProtocolPlus::core_callback_rx_finished);
		_bus->attach_core_callback_tx_finished(this, &ProtocolPlus::core_callback_tx_finished);
		_bus->attach_core_callback_overflow(this, &ProtocolPlus::core_callback_overflow);
		_bus->attach_core_callback_tx_failed(this, &ProtocolPlus::core_callback_tx_failed);

		// Inicializace struktury pro vymenu full/short ID
		srand((unsigned int)_bus->template _protocol->get_timeout_ms() + get_chip_seed());
		_psID->lTime = -ID_REPEAT_PERIOD;	// Zaporny cas -> device pri prvnim pokusu nebude odpocitavat prvni timeout ale jde hned na vec.
		_psID->uiRepeatCntr = 0;
		_psID->ucExchangeComplete = 0;
		_psID->temp_short_id_valid = 0;
		_psID->uc_yoda_part = 0;
		_psID->lTimeEnum = _bus->template _protocol->get_timeout_ms();


#if defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
		_p_bin_dev = new BinDevStructTypeDef;
		_p_bin_dev->uiOffset = 0;
		_p_bin_dev->uiRewrite = 0;
		_p_bin_dev->transfer_in_progress = 0;
#else
		_p_bin_yoda = new BinYodaStructTypeDef;
		_p_bin_yoda->updated_failed = false;
#endif

		PROT_PLUS("[ProtocolPlus: constructor] _my_itf=%s, (%d)\n", _my_itf == ITF_RS485 ? "ITF_RS485" : ( _my_itf == ITF_NRF ? "ITF_NRF" : "ITF_ERR"), _my_itf);

		for (uint8_t var = 0; var < 6; var++) {
			IO_BASE_LVL(iobaselvl->write(1)); 	__NOP();__NOP();__NOP();__NOP();__NOP(); __NOP();__NOP();__NOP();
			IO_BASE_LVL(iobaselvl->write(0));	__NOP();__NOP();
		}
		*/
	};






	bool is_ready(void){
		return plus_state == PLUS_STATE_READY ? true : false;
	}

/*
#if defined(TARGET_BYZANCE_YODAG2)
	void attach_ext_mem(ExtMem * ext_mem){
		_bus->attach_ext_mem(ext_mem);
	}

	uint8_t send_bin(uint32_t binary_len, int16_t short_id, DataTypes binary_type){
		_p_bin_yoda->updated_failed = false;	// Mazu tady, opakovani prenosu v ProtocolBase to nesmaze a nevadi to, ptz tento flag se chape jako celkove neuspech (vcetne pokusu o opakovani).
		return _bus->send_bin(binary_len, short_id, binary_type);
	}
#else
	void attach_int_mem(IntMem * int_mem){
		_int_mem = int_mem;
	}
#endif*/

	/*uint8_t send_data(uint8_t * pucData, uint32_t ulLength, int16_t usShortID){

		// Vygeneruju si nahodny cas a pockam.
		uint32_t pom = (rand() % 32);
		Thread::wait(pom);

		// Pozor, vymena lEnumTime za lRxTout.
#if defined(TARGET_BYZANCE_YODAG2)
		long pom_time = abs((int32_t)((int32_t)_bus->template _protocol->get_timeout_ms() - (int32_t)_bus->template _protocol->_tout->lRxLast)) > ((int32_t)INTEREFACE_FREE_TIME + 20);
#else
		long pom_time = abs((int32_t)((int32_t)_bus->template _protocol->get_timeout_ms() - (int32_t)_bus->template _protocol->_tout->lRxLast)) > (int32_t)INTEREFACE_FREE_TIME;
#endif

		if(pom_time == 0){
			PROT_PLUS("PLUS: linka obsazena (%d, %d)\n", _bus->template _protocol->get_timeout_ms(), _bus->template _protocol->_tout->lRxLast);
			return 1;
		}


		PROT_PLUS("[ProtocolPlus: send_data] len=%dB, dest_short_id=0x%04X\n", ulLength, usShortID);
		return _bus->send_data(pucData, ulLength, usShortID, TYPE_USER_DATA);
	}
*/


	void state_machine(void){
		_bus->state_machine();					// Beh nejnizsi vrstvy protokolu.
		exchange_id_state_machine_new();		// Beh veci okolo enumerace.
		plus_state_machine();
		//binary_transfer_state_machine();	// Beh veci pro prenos binarek.
	}





  /*  uint8_t * get_received_data(void){
    	return _bus->_protocol->get_rx_data();
    }

    uint32_t get_received_data_len(void){
    	return _bus->_protocol->get_rx_data_len();
    }


	bool get_rx_flag(void){
		return _bus->_protocol->get_rx_flag();
	}

    void clear_received_flag(void){
    	_bus->_protocol->clear_rx_flag();
    }

#if defined(TARGET_BYZANCE_YODAG2)
	uint32_t get_update_status(void){
		uint32_t temp = _bus->template get_base()->get_tx_bin_progress();
		PROT_PLUS("[get_update_status] finished %d/100\n", temp);
		return temp;
	}

	BinYodaStructTypeDef * get_p_bin_yoda(void){
		return _p_bin_yoda;
	}

#endif*/





	void core_callback_rx_finished(DataTypes ucType, int16_t device_short_id){
		PROT_PLUS("[callback_core_rx_finished] ucType=%d\n", (uint8_t) ucType);

		// Podle typu dat rozhodnu o tom, kdo bude osbluhovat prijem dat
    /*	switch (ucType) {
    		// Bezna data, obsluhu necham na uzivateli (callback + mazani flagu).
			case TYPE_USER_DATA:
				_sender_callback_rx_finished.call(device_short_id);
				break;

			// Prenos binarky obslouzi tato vrstva sama a pozdeji da vedet vysledek jako celek.
			// Zde konkretne se prijima posledni cast dat binarky - timto prenos konci.
			case TYPE_BINARY_BOOT: case TYPE_BINARY_FIRMWARE:
				binary_transfer_part();
				binary_transfer_finished((uint8_t) ucType, get_received_data_len());
				_bus->template get_base()->clear_rx_flag();		// Rx flag si smazu sam.
				break;

			case TYPE_EXCHANGE_ID:
				exchange_id_rx_finished();
				_bus->template get_base()->clear_rx_flag();		// Rx flag si smazu sam.
				break;

#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)
			case TYPE_EXCHANGE_FORCE:
				exchange_id_force_process();
				_bus->template get_base()->clear_rx_flag();		// Rx flag si smazu sam.
				break;
#endif


			default:
				PROT_PLUS("[UNKNOWN DATA TYPE]\n");
				_bus->template get_base()->clear_rx_flag();		// Rx flag si smazu sam.
				break;
		}
    	BUSDBG("[RX] VYSKOCIM 3.\n");*/
	}


	void core_callback_tx_finished(DataTypes ucType){
		PROT_PLUS("[core_callback_tx_finished] ucType=%d\n", (uint8_t) ucType);

		// Podle typu dat rozhodnu o tom, kdo bude osbluhovat prijem dat
		/*switch (ucType) {
			// Bezna data, obsluhu necham na uzivateli (callback + mazani flagu).
			case TYPE_USER_DATA:
				_sender_callback_tx_finished.call();
				break;
			case TYPE_BINARY_BOOT: case TYPE_BINARY_FIRMWARE:
				_sender_callback_tx_finished.call();	// todo co s tim tady?
				break;

			case TYPE_EXCHANGE_ID:
				exchange_id_tx_finished();
				//PROT_PLUS("   [TYPE_EXCHANGE_ID]\n");
				break;
			case TYPE_EXCHANGE_FORCE:
				//PROT_PLUS("   [TYPE_EXCHANGE_FORCE]\n");
				break;
			default:
				PROT_PLUS("   [UNKNOWN DATA TYPE]\n");
				break;
		}*/
	}





	void core_callback_overflow(void){
		PROT_PLUS("   [core_callback_overflow] spolecny callback pro vsechno\n");
		//_sender_callback_overflow.call(OVERFLOW_ERR_PLUS_LVL);	// Overflow pochazi z nizsi vrstvy protokolu
	}



	void core_callback_tx_failed(DataTypes ucType, bool device_dead, int16_t device_short_id){
		PROT_PLUS("   [core_callback_tx_failed]\n");

		// Podle typu dat rozhodnu o tom, kdo bude osbluhovat prijem dat
		/*switch (ucType) {
			// Bezna data, obsluhu necham na uzivateli.
			case TYPE_USER_DATA:
				_sender_callback_tx_failed.call(TX_ERR_BASE_LVL, device_dead, device_short_id);
				break;

			// Prenos binarky obslouzi tato vrstva sama a pozdeji da vedet vysledek jako celek.
			// Zde konkretne osetrim moznou chybu prenosu.
			case TYPE_BINARY_BOOT: case TYPE_BINARY_FIRMWARE:
				binary_transfer_tx_failed(device_short_id);
				// PROT_PLUS("   [TYPE_BINARY]\n");
				break;

			case TYPE_EXCHANGE_ID:
				PROT_PLUS("   [TYPE_EXCHANGE]\n");
				break;

			default:
				PROT_PLUS("   [UNKNOWN DATA TYPE]\n");
				break;
		}*/
	}



	// Attach funkce na callbacky nahoru do byzance tridy uz na vytridene udalosti, tj. udalosti zajimave z pohledu byzance tridy.
	template<typename Tloc>
	void attach_sender_callback_rx_finished(Tloc *object, void (Tloc::*member)(int16_t device_short_id)) {
		_sender_callback_rx_finished.attach(object, member);
	}
	template<typename Tloc>
	void attach_sender_callback_tx_finished(Tloc *object, void (Tloc::*member)(void)) {
		_sender_callback_tx_finished.attach(object, member);
	}
	template<typename Tloc>
	void attach_sender_callback_overflow(Tloc *object, void (Tloc::*member)(uint8_t)) {
		_sender_callback_overflow.attach(object, member);
	}
	template<typename Tloc>
	void attach_sender_callback_tx_failed(Tloc *object, void (Tloc::*member)(uint8_t, bool, int16_t)) {
		_sender_callback_tx_failed.attach(object, member);
	}


	// Attach funkce na callbacky od enumeracniho procesu a prenosu binarky.
#if defined(TARGET_BYZANCE_YODAG2)
	template<typename Tloc>
	void attach_sender_callback_new_device_found(Tloc *object, void (Tloc::*member)(char *)) {
		//_psID->_sender_callback_new_device_found.attach(object, member);
	}
#else
	/*template<typename Tloc>
	void attach_sender_callback_connection_change(Tloc *object, void (Tloc::*member)(int16_t)) {
		_psID->_sender_callback_connection_change.attach(object, member);
	}


	template<typename Tloc>
	void attach_sender_callback_binary_transfered(Tloc *object, void (Tloc::*member)(uint8_t, uint32_t)) {
		_p_bin_dev->_sender_callback_binary_transfered.attach(object, member);
	}*/


#endif





	// ###################################################################################################
	// ###################################################################################################
	// ###
	// ### Proces enumerace
	// ###
	// ###################################################################################################
	// ###################################################################################################

	void exchange_id_tx_finished(void){
		PROT_PLUS("[exchange_id_tx_finished] nothing\n");
/*
#if defined(TARGET_BYZANCE_YODAG2)
		// Zavolam callback po dokonceni enumerace na strane Yody (tj. Yoda prijel ACK na svoji posledni enumeracni zpravu).
		if(_psID->uc_yoda_send_last_msg == 1){
			_psID->uc_yoda_send_last_msg = 0;	// Nastavim flagy a muzu zacit s dalsi enuemraci
			_psID->uc_yoda_part = 0;	// Nastavim flagy a muzu zacit s dalsi enuemraci
			_psID->lTimeEnum = _bus->template _protocol->get_timeout_ms();

			DevList::set_state(_psID->sShortID, STATE_ENUMERATED);		// Aktualizovat stav zarizeni.
			PROT_PLUS("[YODA] >>> Enemurace uspesne ukoncena.\n");
			_psID->_sender_callback_new_device_found.call((char *)_psID->pcID);
		}
		if(_psID->uc_yoda_nechci_enumeraci == 1){
			_psID->uc_yoda_nechci_enumeraci = 0;
			_psID->uc_yoda_send_last_msg = 0;	// Nastavim flagy a muzu zacit s dalsi enuemraci
			_psID->uc_yoda_part = 0;	// Nastavim flagy a muzu zacit s dalsi enuemraci
			_psID->lTimeEnum = _bus->template _protocol->get_timeout_ms();

			PROT_PLUS("[YODA] >>> Nechci enumeraci.\n");

		}
#endif
*/
	}

	/**
	 * Funkce pro obsluhu vymeny short ID/full ID. Vola se po dokonceni PRIJMU dat.
	 * Podle stavu _psID->ucState se vykonavaji vetve zavisle na typu zarizeni a stavu procesu vymeny ID.
	 */
		// prekopiruju si prijata data.
	void exchange_id_rx_finished(void){
		/*uint8_t pucTxBuff[PCKT_SIZE_ALL * 2], pucRxBuff[PCKT_SIZE_ALL * 2], ucRxLen, pom;


#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)
		// Ve chvili, kdy uz se device enumeroval, ho uz zadne zpravy z enumerace nezajimaji, konci ve fci.
		if(_psID->ucExchangeComplete == 1){
			PROT_PLUS("[DEVICE] _psID->ucExchangeComplete == 1, return..\n");
			return;
		}
#endif

		// Prevezmu dorucena data jejich delku.
		ucRxLen = _bus->template get_base()->get_rx_data_len() < sizeof(pucRxBuff) ? _bus->template get_base()->get_rx_data_len() : sizeof(pucRxBuff);
		memcpy(pucRxBuff, _bus->template get_base()->get_rx_data(), ucRxLen);


		switch(pucRxBuff[0]){
			// Vykonava YODA: device mu poslal 1. zpravu se svym full ID
			case ID_EXCHANGE_STEP_1:
#if defined(TARGET_BYZANCE_YODAG2)
#if ENUM_PART_CHECK
				if(_psID->uc_yoda_part == 0){
					PROT_PLUS("[YODA] ID_EXCHANGE_STEP_1: splneno\n");
					_psID->uc_yoda_part = 1;
					_psID->lTimeEnum = _bus->template _protocol->get_timeout_ms();
				}else{
					PROT_PLUS("[YODA] ID_EXCHANGE_STEP_1: NEsplneno, return.. (%d, %4dms)\n", _psID->uc_yoda_part, _psID->lTimeEnum - _bus->template _protocol->get_timeout_ms());
					return;
				}
#endif
				PROT_PLUS("[YODA] ID_EXCHANGE_STEP_1: Prijato full ID od DEV (%dB).\n", ucRxLen);
				get_full_id((char *)pucTxBuff);
				PROT_PLUS("[YODA] My Full ID = %s.\n", pucTxBuff);
				_psID->uc_yoda_send_last_msg = 0;

				// Prekopiruji si Full ID a pridam koncovaci znak (nulty byte = ID faze enumerace).
				memcpy((void *)_psID->pcID, (const void *)(pucRxBuff + 1), FULL_ID_LENGTH);
				_psID->pcID[FULL_ID_LENGTH ] = '\0';

				// Prihodim device do listu, ziskam short ID, nastavim interface a state.
				// OLD: _psID->sShortID = DevList::add_device((char *) _psID->pcID, false);
				DevList::add_device(&(_psID->sShortID), (char *) _psID->pcID, false);

				DevList::set_itf(_psID->sShortID, _my_itf);			// Ulozit interface, kde zarizeni komunikuje.
				DevList::set_state(_psID->sShortID, STATE_ALIVE);	// Aktualizovat stav zarizeni.
				PROT_PLUS("[YODA] Device full ID=%s, short ID=0x%04X, %s\n", (char *)_psID->pcID,  (int16_t)_psID->sShortID, _my_itf == ITF_RS485 ? "ITF_RS485" : ( _my_itf == ITF_NRF ? "ITF_NRF" : "ITF_ERR"));


#if ODMITNOU_ENUMERACI
				bool temp_saved;

				// Pokud device neni v listu se statusem is_saved==true, nebavim se s nim vubec.
				if(DevList::is_saved(&temp_saved, (const char *)_psID->pcID) != DEVLIST_OK){
					PROT_PLUS("[YODA] Chyba pri vycitani save statusu, Device full ID=%s.\n", (char *)_psID->pcID);
				}

				if(temp_saved == false){
					PROT_PLUS("[YODA] Enumerace zakazana, Device full ID=%s.\n", (char *)_psID->pcID);

					// Vytvorim odpoved pro device (full + nechci te enumerovat), nulty byte = ID faze enumerace.
					memcpy((char *)(pucTxBuff + 1), (char *)_psID->pcID, FULL_ID_LENGTH);
					pucTxBuff[0] = ID_EXCHANGE_STEP_2;
					pucTxBuff[FULL_ID_LENGTH + 1] = '_';
					pucTxBuff[FULL_ID_LENGTH + 2] = 0xFF;	// Tri 0xFF za sebou misto Short ID znaci,
					pucTxBuff[FULL_ID_LENGTH + 3] = 0xFF;	// ze enumerace ma byt zastavena.
					pucTxBuff[FULL_ID_LENGTH + 4] = 0xFF;
					pucTxBuff[FULL_ID_LENGTH + 5] = '\0';

					_psID->uc_yoda_nechci_enumeraci = 1;
				}else
#endif
				{
					PROT_PLUS("[YODA]  Enumerace povolena. Device full ID=%s, short ID=0x%04X, %s\n", (char *)_psID->pcID,  (int16_t)_psID->sShortID, _my_itf == ITF_RS485 ? "ITF_RS485" : ( _my_itf == ITF_NRF ? "ITF_NRF" : "ITF_ERR"));

					// Vytvorim odpoved pro device (full + short ID), nulty byte = ID faze enumerace.
					memcpy((char *)(pucTxBuff + 1), (char *)_psID->pcID, FULL_ID_LENGTH);
					pucTxBuff[0] = ID_EXCHANGE_STEP_2;
					pucTxBuff[FULL_ID_LENGTH + 1] = '_';
					pucTxBuff[FULL_ID_LENGTH + 2] = (_psID->sShortID & 0xFF00) >> 8;
					pucTxBuff[FULL_ID_LENGTH + 3] = _psID->sShortID & 0x00FF;
					pucTxBuff[FULL_ID_LENGTH + 4] = '\0';
					pucTxBuff[FULL_ID_LENGTH + 5] = '\0';
				}
				Thread::wait(1);	// Bezpecnosti hodnota, bezprostredni vyslani po prijmu muze ohrozit protokol.
				pom = 0;

				do{
					Thread::wait(1);
					if(pom > 5){

						if(abs((int32_t)((int32_t)_bus->template _protocol->get_timeout_ms() - (int32_t)_bus->template _protocol->_tout->lRxLast)) > (int32_t)20){
							PROT_PLUS("[YODA] vynutim ready (%d)", (uint32_t)_bus->template _protocol->is_ready());
							_bus->template _protocol->set_ready(true);	// zkusim to vynutit

						}
					}
					pom++;
					PROT_PLUS("[YODA] Odeslu packet (%d)", pom);

				}while((_bus->send_data((uint8_t *)pucTxBuff, FULL_ID_LENGTH + 5, SHORT_ID_DEV_ENUM, TYPE_EXCHANGE_ID) != 0) && (pom < 10));


		#endif
				break;


			// Vykonava Device: Yoda mu poslal full + short ID.
			case ID_EXCHANGE_STEP_2:
#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)

#if ENUM_PART_CHECK
				if(_psID->uc_device_part == 1){
					PROT_PLUS("[Device] ID_EXCHANGE_STEP_2: splneno\n");
					//_psID->uc_device_part = 2;
				}else{
					PROT_PLUS("[Device] ID_EXCHANGE_STEP_2: NEsplneno, return..(%d)\n", _psID->uc_device_part);
					return;
				}
#endif

				PROT_PLUS("[Device] ID_EXCHANGE_STEP_2\n");

				for(uint8_t i = 0; i < FULL_ID_LENGTH; i++){
					if(_psID->pcID[i] != pucRxBuff[i + 1]){
						PROT_PLUS("Nesedi overovane full ID, zahazuju data, i=%d, tj:\n", i);
						PROT_PLUS("get=%s, expect=%s\n", _psID->pcID, (pucRxBuff + 1));

						*(_bus->template get_base()->get_my_short_id()) = SHORT_ID_DEV_DEF;	// Nepovedlo se to, vratim vychozi adresu.
						return;
					}
				}

#if ODMITNOU_ENUMERACI
				if((pucRxBuff[FULL_ID_LENGTH + 2] == 0xFF) && (pucRxBuff[FULL_ID_LENGTH + 3] == 0xFF) && (pucRxBuff[FULL_ID_LENGTH + 4] == 0xFF)){
					PROT_PLUS("[Device] Enumerace zakazana, koncim s ni.\n");
					*(_bus->template get_base()->get_my_short_id()) = SHORT_ID_DEV_DISABLE;		// Adresa po odmitnuti enumerace.
					_psID->ucExchangeComplete = 1;		// Tim by se mely prestat vykonavat veci spojene s enuemraci.
					return;
				}
#endif


				_psID->sShortID = ((uint16_t)pucRxBuff[FULL_ID_LENGTH + 2] << 8) + (uint16_t)pucRxBuff[FULL_ID_LENGTH + 3];
				*(_bus->template get_base()->get_my_short_id()) = _psID->sShortID;		// Nastavim sam sobe novou adresu
				_psID->temp_short_id_valid = 0xFF;										// Zapisu si, ze mam docasne short ID


				if(!((*(_bus->template get_base()->get_my_short_id()) >= 0) && (*(_bus->template get_base()->get_my_short_id()) < 1024))){
					PROT_PLUS("Ziskane Short ID od Yody je blbost: 0x%04X (0x%04X)\n", *(_bus->template get_base()->get_my_short_id()), _psID->sShortID);

					*(_bus->template get_base()->get_my_short_id()) = SHORT_ID_DEV_DEF;
					return;
				}
				// Posunu se o krok dal po testech vyse.
				_psID->uc_device_part = 2;


				PROT_PLUS("[Device] Received full (%s) + short ID (0x%04X) od Yody, UKLADAM a odesilam zpet (%dB), addr=0x%04X\n", (char *)(pucRxBuff + 1), (uint16_t)_psID->sShortID, _bus->template get_base()->get_rx_data_len(), SHORT_ID_YODA);

				memcpy((void *)pucTxBuff, (const void *)pucRxBuff, FULL_ID_LENGTH + 4);
				pucTxBuff[0] = ID_EXCHANGE_STEP_3;


				Thread::wait(1);	// Bezpecnosti hodnota, bezprostredni vyslani po prijmu muze ohrozit protokol.
				pom = 0;

				do{
					Thread::wait(1);
					if(pom > 5){

						if(abs((int32_t)((int32_t)_bus->template _protocol->get_timeout_ms() - (int32_t)_bus->template _protocol->_tout->lRxLast)) > (int32_t)20){
							PROT_PLUS("[YODA] vynutim ready (%d)", (uint32_t)_bus->template _protocol->is_ready());
							_bus->template _protocol->set_ready(true);	// zkusim to vynutit

						}
					}
					pom++;
					PROT_PLUS("[YODA] Odeslu packet (%d)", pom);

				}while((_bus->send_data((uint8_t *)pucTxBuff, FULL_ID_LENGTH + 4, SHORT_ID_YODA, TYPE_EXCHANGE_ID) != 0) && (pom < 10));
				break;
#endif


			// Vykonava YODA: Device poslal do Yody full + short ID na kontrolu.
			case ID_EXCHANGE_STEP_3:
#if defined(TARGET_BYZANCE_YODAG2)

#if ENUM_PART_CHECK
				if(_psID->uc_yoda_part == 1){
					PROT_PLUS("[YODA] ID_EXCHANGE_STEP_3: splneno\n");
					//_psID->uc_yoda_part = 2;
				}else{
					PROT_PLUS("[YODA] ID_EXCHANGE_STEP_3: NEsplneno, return.. (%d, %4dms)\n", _psID->uc_yoda_part, _psID->lTimeEnum - _bus->template _protocol->get_timeout_ms());
					return;
				}
#endif


				PROT_PLUS("[YODA] ID_EXCHANGE_STEP_3\n");

				for(uint8_t i = 0; i < FULL_ID_LENGTH; i++){
					if(_psID->pcID[i] != pucRxBuff[i + 1]){
						PROT_PLUS("Nesedi overovane full ID, zahazuju data (!= 1pckt), i=%d, tj:\n", i);
						PROT_PLUS("get=%s, expect=%s\n", _psID->pcID, (pucRxBuff + 1));

						//DevList::set_state(_psID->sShortID, STATE_ALIVE);		// Aktualizovat stav zarizeni.
						//DevList::remove_device((char *) _psID->pcID);			// Odeberu drive pridany device
						return;
					}
				}

				_psID->sShortID = ((uint16_t)pucRxBuff[FULL_ID_LENGTH + 2] << 8) + (uint16_t)pucRxBuff[FULL_ID_LENGTH + 3];
				PROT_PLUS("[YODA] Yoda zpetne prijal full + short ID=0x%04X (%dB)\n", (int16_t)_psID->sShortID, ucRxLen);


				// Poznamka o tom, ze jsem v posledni fazi a ze dalsi prijate ACK uz je opravdovy konec enumerace (na strane Yody)
				_psID->uc_yoda_send_last_msg = 1;

				_psID->uc_yoda_part = 2; // Ukoncovaci faze
				_psID->lTimeEnum = _bus->template _protocol->get_timeout_ms();


				// Odeslu jeste ukoncovaci zpravu do device - obsahuje Short ID device.
				pucTxBuff[0] = ID_EXCHANGE_STEP_4;
				pucTxBuff[1] = (_psID->sShortID & 0xFF00) >> 8;
				pucTxBuff[2] = _psID->sShortID & 0x00FF;
				pucTxBuff[3] = '\0';

				PROT_PLUS("[YODA] Odeslu 4. zpravu (ukoncovaci).\n");

				Thread::wait(1);	// Bezpecnosti hodnota, bezprostredni vyslani po prijmu muze ohrozit protokol.
				pom = 0;

				do{
					Thread::wait(1);
					if(pom > 5){

						if(abs((int32_t)((int32_t)_bus->template _protocol->get_timeout_ms() - (int32_t)_bus->template _protocol->_tout->lRxLast)) > (int32_t)20){
							PROT_PLUS("[YODA] vynutim ready (%d)", (uint32_t)_bus->template _protocol->is_ready());
							_bus->template _protocol->set_ready(true);	// zkusim to vynutit
						}
					}
					pom++;
					PROT_PLUS("[YODA] Odeslu packet (%d)", pom);
				}while(_bus->send_data((uint8_t *)pucTxBuff, 8, (int16_t)_psID->sShortID, TYPE_EXCHANGE_ID) && (pom < 10));
#endif
				break;


			// Vykonava Device: Yoda mu poslal ukoncovaci zpravu.
			case ID_EXCHANGE_STEP_4:
#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)

#if ENUM_PART_CHECK
				if(_psID->uc_device_part == 2){
					PROT_PLUS("[Device] ID_EXCHANGE_STEP_4: splneno\n");
					//_psID->uc_device_part = 2;
				}else{
					PROT_PLUS("[Device] ID_EXCHANGE_STEP_4: NEsplneno, return..\n");
				}
#endif

				// Otestuji, jestli Yoda poslal to spravne ID a jestli se to nidke nepomichalo.
				if(((uint16_t)pucRxBuff[1] << 8) + (uint16_t)pucRxBuff[2] == (int16_t)_psID->sShortID){
					// Zavolam callback po dokonceni enumerace device
					_psID->_sender_callback_connection_change.call((int16_t)_psID->sShortID);
					_psID->ucExchangeComplete = 1;
					_psID->uc_device_part = 3;
					_psID->temp_short_id_valid = 1;	// Reknu, ze docasne Short ID uz je na furt platne.


					PROT_PLUS("[DEV] Exchange ID FINISHED (%d/%d), DEVICE NEW SHORT ID=0x%04X\n",  _psID->uiRepeatCntr, ID_REPEAT_ATTEMPT, *(_bus->template get_base()->get_my_short_id()));
					PROT_PLUS("[DEV] >>> Enemurace uspesne ukoncena (Exchange complete=%d).\n", _psID->ucExchangeComplete);

				}else{
					*(_bus->template get_base()->get_my_short_id()) = SHORT_ID_DEV_DEF;	// Nepovedlo se to, vratim vychozi adresu.

					PROT_PLUS("[DEV] Step ID_EXCHANGE_STEP_4 failed: 0x%04X, 0x%04X.\n", ((uint16_t)pucRxBuff[1] << 8) + (uint16_t)pucRxBuff[2], (int16_t)_psID->sShortID);
				}
				break;
#endif
			default:
				break;
		}
		*/
	}



	/**
	 * Funkce pro obsluhu vymeny short ID/full ID. Hlavni fce stavoveho automatu.
	 * Disponuje ji pouze zarizeni typu device, ptz ony inicializuji vymenu ID (sami se nahlasi po pripojeni do napajeni).
	 */
	inline void exchange_id_state_machine(void){
/*

		#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)
		uint8_t pucTxBuff[PCKT_SIZE_ALL * 2];

#if ENUM_PART_CHECK
		// Pokud bych zustal viset na docasnem Short ID, po case ho zneplatnim.
		if((_psID->temp_short_id_valid == 0xFF) && (abs((int32_t)((int32_t)_bus->template _protocol->get_timeout_ms() - (int32_t)_psID->lTimeTempShortId)) > ((int32_t) 500))){
			_psID->temp_short_id_valid = 0;
			*(_bus->template get_base()->get_my_short_id()) = SHORT_ID_DEV_DEF;	// Nepovedlo se to, vratim vychozi adresu.
			PROT_PLUS("Platnost docasneho Short ID vyprsela.\n");
		}
#endif


		long pom_time = abs((int32_t)((int32_t)_bus->template _protocol->get_timeout_ms() - (int32_t)_bus->template _protocol->_tout->lEnumTime)) > (int32_t)100;
		IO_BASE_LVL(iobaselvl->write(0);)
		IO_BASE_LVL(iobaselvl->write(1);) __NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
		IO_BASE_LVL(iobaselvl->write(0);)

		if(pom_time == 0){
			//BUSDBG("---------- Jeste nemohu vyslat (%d). return;\n", abs((int32_t)((int32_t)_tout->read_ms() - (int32_t)_tout->lRxTout)));
			IO_BASE_LVL(iobaselvl->write(0);)
			//_tout->lLastAck = (int32_t)_bus->template _protocol->get_timeout_ms()
				return;
		}else{
			IO_BASE_LVL(iobaselvl->write(1);)
				//BUSDBG("---------- Uz necekam.. %d", abs((int32_t)((int32_t)_tout->read_ms() - (int32_t)_tout->lRxTout)));
		}



		// Dokud mam vychozi adresu, budu se snazit o vymenu ID znovu a znovu
		if ((_psID->ucExchangeComplete == 1) || (_psID->uiRepeatCntr > ID_REPEAT_ATTEMPT)){
			//PROT_PLUS("DeviceExchangeID - Return.\n");
			return;
		}


		// Pokud vyprsel timeout, pokusim se vysilani zopakovat. K periode opakovani davam nahodny cas
		// (pro pripad, ze by dva device byly spolu ve fazi a presne periodicke opakovani by nikam nevedlo).
		if((abs((int32_t)((int32_t)_bus->template _protocol->get_timeout_ms() - (int32_t)_psID->lTime)) > ((int32_t)ID_REPEAT_PERIOD * _psID->uiRepeatCntr + (rand() % 1000))) != 0){
			PROT_PLUS("ID_EXCHANGE_STEP_0 (%d/%d) - %d\n", _psID->uiRepeatCntr, ID_REPEAT_ATTEMPT, _psID->ucExchangeComplete);

			// Vygeneruju si nahodny cas a pockam.
			uint32_t pom = (((rand() % (8 + 2*_psID->uiRepeatCntr)) + 1) << 3);
			Thread::wait(pom);

			long pom_time = abs((int32_t)((int32_t)_bus->template _protocol->get_timeout_ms() - (int32_t)_bus->template _protocol->_tout->lEnumTime)) > (int32_t)INTEREFACE_FREE_TIME;

			if(pom_time == 0){
				IO_BASE_LVL(iobaselvl->write(0);)
				return;
			}


			_psID->lTime = _bus->template _protocol->get_timeout_ms();	// Zapisu si aktualni cas tohoto odesilaciho pokusu.
			_psID->uiRepeatCntr++;										// Inkrementuji poctiadlo pokusu az potom, co to orpavdu zkusim (tj az po returnu vyse).


			get_full_id((char *) _psID->pcID);			// Ziskam svoje full ID.
			pucTxBuff[0] = ID_EXCHANGE_STEP_1;			// Reknu, v jakem jsem stavu.
			strncpy((char *)(pucTxBuff + 1), (char *) _psID->pcID, FULL_ID_LENGTH);	// Ulozim ke stavu kopii Full ID.


			PROT_PLUS("Device wait %dms, prave odeslal full ID (%s), addr=%d, rpt=%d\n", pom,  _psID->pcID, SHORT_ID_YODA, _psID->uiRepeatCntr);
			_bus->get_base()->clear_rx_pckt_buff();	// Procistim si buffery, abych zacal na cisto.
			*(_bus->get_base()->get_my_short_id()) = SHORT_ID_DEV_ENUM;


			IO_BASE_LVL(iobaselvl->write(1);)
			IO_BASE_LVL(iobaselvl->write(0);) __NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
			IO_BASE_LVL(iobaselvl->write(1);) __NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
			IO_BASE_LVL(iobaselvl->write(0);) __NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
			IO_BASE_LVL(iobaselvl->write(1);)


			// Vcelku hnusna vec, resi udalost, kdy se device mysli, ze sbernice je obsazena a ona neni ci byt nemusi.
			// Sbernice je volna, ale muzu byt uvaznuty. Jelikoz device jeste nekomunikuje, muzu si dovolit nastavit flag natvrdo.
			if (_bus->get_base()->is_ready() == false){
				PROT_PLUS("ERROR\nERROR\nERROR\nERROR\nERROR\n");
				_bus->get_base()->set_ready(true);
			}


			// Hodnota v pom by mela byt v pohode, ptz set_ready() to pripravi.
			pom = _bus->send_data((uint8_t *)pucTxBuff, FULL_ID_LENGTH + 1, SHORT_ID_YODA, TYPE_EXCHANGE_ID);	// Odeslu data.
			_bus->get_base()->state_machine();	// Zavolam si state machine, abych odeslani urychlil.
			_bus->get_base()->state_machine(); // Kolize se state machine by nastat nemal,ptz je to stejne vlakno a v soucasnosti tudiz bezet nemuze

			_psID->uc_device_part = 1;
			_psID->temp_short_id_valid = 0;
			_psID->lTimeTempShortId = _bus->template _protocol->get_timeout_ms();	// Aktualizace casu.
		}

#else
#if ENUM_PART_CHECK
		// Reinit enumeracni procesu po dobe necinnosti/neuspechu
		if((abs((int32_t)((int32_t)_bus->template _protocol->get_timeout_ms() - (int32_t)_psID->lTimeEnum)) > ((int32_t) 45))){
			_psID->lTimeEnum = _bus->template _protocol->get_timeout_ms();
			_psID->uc_yoda_part = 0;
		}

#endif
#endif*/

	}


	inline void plus_state_machine(void){
		int16_t pom;

		// Mam co odesilat?
		if(plus_send){
			//PROT_PLUS("plus_state_machine...\n");

			pom = _bus->template send_data(plus_send_tranfer->all, plus_send_tranfer->item.bLen, plus_send_short_id, plus_send_multiple, plus_send_need_ack);
			if(pom >= 0){
				PROT_PLUS_ENUM("Odeslano do base.. TID=%d\n", (int16_t) pom);
				plus_send = false;
			}else{
				PROT_PLUS_ENUM("Obsazeno.. ERR=%d\n", (int16_t) pom);
				plus_send_cntr++;
				if(plus_send_cntr > 50){
					PROT_PLUS_ALL("[PLUS] Nepovedlo se odeslat data (base stale obsazeno, %d).\n\n", plus_send_cntr)
					plus_send = false;
				}
			}

		}

	}


	uint8_t plus_add_sending_front(TransferAllStructTypeDef * trans_data, int16_t dest_id, bool multiple = false, bool need_ack = true){

		PROT_PLUS("plus_add_sending_front: entered\n")
		plus_send = true;
		plus_send_short_id = dest_id;
		plus_send_tranfer = trans_data;
		plus_send_cntr = 0;
		plus_send_multiple = multiple;
		plus_send_need_ack = need_ack;

		return 0;
	}



	inline void exchange_id_state_machine_new(void){
		EnumerationStructTypeDef		temp_enum_pckt;

		#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)
			// Je enumerace uz hotova?
			if(enum_state == ENUM_STATE_FINISHED){
				return;	// Ano, koncim zde.
			}

			// Jeste jsem s ni ani nezacal?
			if(enum_state == ENUM_STATE_NONE){
				enum_state = ENUM_STATE_PROGRESS;	// Zacnu
				plus_state = PLUS_STATE_BUSY_TX;

				// Ziskam sve FULL ID a ulozim ho do struktury.
				get_full_id((char *) temp_enum_pckt.item.full_id);
				temp_enum_pckt.item.full_id[FULL_ID_LENGTH] = '\0';
				PROT_PLUS_ENUM("[DEV] My Full ID = %s.\n", (char *) temp_enum_pckt.item.full_id);

				// Jde o prvni krok enumerace.
				temp_enum_pckt.item.step = ID_EXCHANGE_STEP_1;
				temp_enum_pckt.item.short_id = SHORT_ID_DEV_ENUM;
				temp_enum_pckt.item.type = 7;

				// Hodim enum. data do struktury plusove vrstvy
				plus_transfer.item.bType = PLUS_TYPE_ENUM;	// Jsou to data enum. vrstvy
				memcpy(plus_transfer.item.data, temp_enum_pckt.all, sizeof(EnumerationStructTypeDef)); // Nakopiruju, co enum. vrstva chce poslat
				plus_transfer.item.bLen = sizeof(EnumerationStructTypeDef) + 4;		// Reknu, koli kdat jsem poslal - hlavicka + data
				plus_transfer.item.bCRC = calc_crc(&plus_transfer.all[1], plus_transfer.item.bLen);	// Dopocitam CRC a ulozi


				/*PROT_PLUS_ENUM("[DEV] crc=0x%02X\n", transfer_data.item.bCRC);
				PROT_PLUS_ENUM("[DEV] len=0x%02X\n", transfer_data.item.bLen);
				PROT_PLUS_ENUM("[DEV] type=0x%02X\n", transfer_data.item.bType);


				EnumerationStructTypeDef		loc;
				memcpy(loc.all, transfer_data.item.data, sizeof(EnumerationStructTypeDef));


				PROT_PLUS_ENUM("[DEV] full_id=%s\n", loc.item.full_id);
				PROT_PLUS_ENUM("[DEV] shor_id=%d\n", (uint32_t) loc.item.short_id);
				PROT_PLUS_ENUM("[DEV] step=%d\n", loc.item.step);
				PROT_PLUS_ENUM("[DEV] type=%d\n", loc.item.type);

				for(uint8_t i = 0; i < 32; i++){
					PROT_PLUS_ENUM("0x%02X, ", loc.all[i]);
				}*/


				// Zmenim si adresu.
				_bus->get_base()->set_my_short_id(SHORT_ID_DEV_ENUM);

				// Odeslu to ven z Device
				plus_add_sending_front(&plus_transfer, SHORT_ID_YODA, true, true);

			}



			if(enum_state == ENUM_STATE_PROGRESS){



			}
		#endif




	}




		void plus_core_callback_tx_finished(const PureTxDataStructTypeDef * tx_data){
			PROT_PLUS("[PLUS] ***plus_core_callback_TX_finished***\n");
			PROT_PLUS("[PLUS] PureTxData: :len=%dB, dest_id=0x%03X, TID=%d\n", tx_data->data_len, tx_data->dest_short_id, tx_data->transaction_id);

			TransferAllStructTypeDef * loc = (TransferAllStructTypeDef *)tx_data->data;
			PROT_PLUS("[PLUS] TransferAll: crc=0x%02X, len=%d, type=%dB\n", loc->item.bCRC, loc->item.bLen, loc->item.bType);

			// Vytahnu si typ dat a podle toho pokracuju dal.
			switch(loc->item.bType){
				case PLUS_TYPE_USER:
					break;
				case PLUS_TYPE_ENUM:

					#if defined(TARGET_BYZANCE_YODAG2)

					if(((EnumerationStructTypeDef *)loc->item.data)->item.step == ID_EXCHANGE_STEP_4){
						// todo callback new_device_found - yoda
						PROT_PLUS("[PLUS] todo callback new_device_found - yoda\n");
						plus_state = PLUS_STATE_READY;

					}
					#endif
					break;
				case PLUS_TYPE_BIN:
					break;
				default:
					PROT_PLUS_ALL("[PLUS] ERROR - neplatny data typ\n\n");
			}
		}




		void plus_core_callback_rx_finished(PureRxDataStructTypeDef * rx_data){
			PROT_PLUS("[PLUS] ***plus_callback_RX_finished***\n");
			PROT_PLUS("[PLUS] PureRxData: :len=%dB, src_id=0x%03X, picked=%d, time=%d\n", rx_data->data_buff_filled, rx_data->src_short_id, rx_data->picked_up, rx_data->time);

			plus_state = PLUS_STATE_BUSY_RX;	// Reknu si, ze prijimam.

			TransferAllStructTypeDef * loc = (TransferAllStructTypeDef *)rx_data->data;
			PROT_PLUS("[PLUS] TransferAll: crc=0x%02X, len=%d, type=%dB\n", loc->item.bCRC, loc->item.bLen, loc->item.bType);

			// Vytahnu si typ dat a podle toho pokracuju dal.
			switch(loc->item.bType){
				case PLUS_TYPE_USER:

					break;
				case PLUS_TYPE_ENUM:
					for(uint8_t i = 0; i < 32; i++){
						PROT_PLUS_ENUM("0x%02X, ", ((EnumerationStructTypeDef *)loc->item.data)->all[i]);
					}

					PROT_PLUS("Full ID pred predanim=\"%s\"\n", ((EnumerationStructTypeDef *)loc->item.data)->item.full_id);
					plus_enum_callback_rx_finished((EnumerationStructTypeDef *)loc->item.data);
					break;
				case PLUS_TYPE_BIN:
					break;
				default:
					PROT_PLUS_ALL("[PLUS] ERROR - neplatny data typ\n\n");
			}

			// Data jsem si vyzvedl
			rx_data->picked_up = PICKED_UP_STATES_DATA_PICKED;
		}

		void plus_core_callback_overflow(void){
			PROT_PLUS("[plus_callback_overflow] \n");
		}
		void plus_core_callback_tx_failed(const PureTxDataStructTypeDef * tx_data){
			PROT_PLUS("[plus_callback_TX_failed] \n");
		}




		void plus_enum_callback_rx_finished(EnumerationStructTypeDef * incomming_data){
			EnumerationStructTypeDef		temp_enum_pckt;
			char							pole[30];

			PROT_PLUS_ENUM("[ENUM] full_id=%s\n", incomming_data->item.full_id);
			PROT_PLUS_ENUM("[ENUM] shor_id=%d\n", (uint32_t) incomming_data->item.short_id);
			PROT_PLUS_ENUM("[ENUM] step=%d\n", incomming_data->item.step);
			PROT_PLUS_ENUM("[ENUM] type=%d\n", incomming_data->item.type);


			switch(incomming_data->item.step){
				// Vykonava YODA: device mu poslal 1. zpravu se svym full ID
				case ID_EXCHANGE_STEP_1:
#if defined(TARGET_BYZANCE_YODAG2)
					PROT_PLUS_ENUM("\n[ENUM] ID_EXCHANGE_STEP_1\n");

					DevList::add_device(&(enum_data.short_id), (char *) incomming_data->item.full_id, false);	// Pridam Device do listu, ulozim jeho short id do prac. struktury.
					DevList::set_itf(enum_data.short_id, _my_itf);						// Ulozit interface, kde zarizeni komunikuje.
					DevList::set_state(enum_data.short_id, STATE_ALIVE);				// Aktualizovat stav zarizeni.
					memcpy(enum_data.full_id, incomming_data->item.full_id, FULL_ID_LENGTH + 1);	// Ulozim si do prac. struktuy jeste full ID
					PROT_PLUS_ENUM("[ENUM][YODA] Device full ID=%s, short ID=0x%0X, %s\n", (char *)enum_data.full_id, (int16_t)enum_data.short_id, _my_itf == ITF_RS485 ? "ITF_RS485" : ( _my_itf == ITF_NRF ? "ITF_NRF" : "ITF_ERR"));

					// Pokud device neni v listu se statusem is_saved==true, nebavim se s nim vubec.
					bool temp_saved;
					if(DevList::is_saved(&temp_saved, (char *) incomming_data->item.full_id) != DEVLIST_OK){
						PROT_PLUS_ALL("[YODA] Chyba pri vycitani save statusu, Device full ID=%s.\n", (char *)incomming_data->item.full_id);
						enum_state = ENUM_STATE_FINISHED;
						plus_state = PLUS_STATE_READY;
						return;
					}

					// Device neni saved, nebudu se s nim bavit.
					if(temp_saved == false){
						PROT_PLUS_ENUM("[ENUM][YODA] Enumerace zakazana, Device full ID=%s.\n", (char *)enum_data.full_id);
						enum_data.short_id = -1;
						enum_state = ENUM_STATE_FINISHED;
						//plus_state = PLUS_STATE_READY;	// Tady ne, transakce konci az po rx_finished callbacku
					}else {
						PROT_PLUS_ENUM("[ENUM][YODA]  Enumerace povolena. Device full ID=%s, short ID=0x%0X, %s\n", (char *)enum_data.full_id, (int16_t)enum_data.short_id, _my_itf == ITF_RS485 ? "ITF_RS485" : ( _my_itf == ITF_NRF ? "ITF_NRF" : "ITF_ERR"));
						//enum_data.short_id = enum_data.short_id;
					}

					// Pripravim si pckt pro odeslani zpatky
					memcpy(temp_enum_pckt.item.full_id, enum_data.full_id, FULL_ID_LENGTH + 1);	// Nakopiruju Full ID
					temp_enum_pckt.item.step = ID_EXCHANGE_STEP_2;		// Jde o DRUHY krok enumerace.
					temp_enum_pckt.item.short_id = enum_data.short_id;	// Zapisu prirazeno short id
					temp_enum_pckt.item.type = 7;						// fixme bez vyznamu

					// Hodim enum. data do struktury plusove vrstvy (vytvorim transfer data object).
					plus_transfer.item.bType = PLUS_TYPE_ENUM;	// Jsou to data enum. vrstvy
					memcpy(plus_transfer.item.data, temp_enum_pckt.all, sizeof(EnumerationStructTypeDef)); // Nakopiruju, co enum. vrstva chce poslat
					plus_transfer.item.bLen = sizeof(EnumerationStructTypeDef) + 4;		// Reknu, koli kdat jsem poslal - hlavicka + data
					plus_transfer.item.bCRC = calc_crc(&plus_transfer.all[1], plus_transfer.item.bLen);	// Dopocitam CRC a ulozi



					/*PROT_PLUS_ENUM("[DEV] crc=0x%02X\n", transfer_data.item.bCRC);
					PROT_PLUS_ENUM("[DEV] len=%d\n", transfer_data.item.bLen);
					PROT_PLUS_ENUM("[DEV] type=%d\n", transfer_data.item.bType);



					memcpy(temp_enum_pckt.all, transfer_data.item.data, sizeof(EnumerationStructTypeDef));

					PROT_PLUS_ENUM("[DEV] full_id=%s\n", temp_enum_pckt.item.full_id);
					PROT_PLUS_ENUM("[DEV] shor_id=%d\n", (uint32_t) temp_enum_pckt.item.short_id);
					PROT_PLUS_ENUM("[DEV] step=%d\n", temp_enum_pckt.item.step);
					PROT_PLUS_ENUM("[DEV] type=%d\n", temp_enum_pckt.item.type);*/

					// Odeslu to do Device zpatky.
					plus_add_sending_front(&plus_transfer, incomming_data->item.short_id, true, true);
#endif
					break;



					// Vykonava Device: Yoda mu poslal full + short ID.
					case ID_EXCHANGE_STEP_2:
#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)
						PROT_PLUS_ENUM("\n[ENUM] ID_EXCHANGE_STEP_2\n");

						get_full_id(pole);			// Ziskam svoje full ID.

						// Pokud se Full ID lisi, je to chyba.
						if(strncmp((char *) incomming_data->item.full_id, pole, FULL_ID_LENGTH + 1) != 0){
							PROT_PLUS_ENUM("[ENUM][DEV] Nesedi overovane full ID, zahazuju data.\n");
							PROT_PLUS_ENUM("[ENUM][DEV] get=%s, expect=%s\n", incomming_data->item.full_id, pole);
							enum_state = ENUM_STATE_FINISHED;
							plus_state = PLUS_STATE_READY;
							return;
						}

						// Byla enuemrace zakazana?
						if(incomming_data->item.short_id == -1){
							_bus->get_base()->set_my_short_id(SHORT_ID_DEV_DISABLE);
							enum_state = ENUM_STATE_FINISHED;
							plus_state = PLUS_STATE_READY;
						}


						// Zmenim si adresu.
						_bus->get_base()->set_my_short_id(incomming_data->item.short_id);

						// Pripravim data k odeslani.
						strncpy((char *)temp_enum_pckt.item.full_id, (char *)incomming_data->item.full_id, FULL_ID_LENGTH + 1);
						temp_enum_pckt.item.short_id = incomming_data->item.short_id;
						temp_enum_pckt.item.step = ID_EXCHANGE_STEP_3;
						temp_enum_pckt.item.type = 7;

						// Hodim enum. data do struktury plusove vrstvy (vytvorim transfer data object).
						plus_transfer.item.bType = PLUS_TYPE_ENUM;	// Jsou to data enum. vrstvy
						memcpy(plus_transfer.item.data, temp_enum_pckt.all, sizeof(EnumerationStructTypeDef)); // Nakopiruju, co enum. vrstva chce poslat
						plus_transfer.item.bLen = sizeof(EnumerationStructTypeDef) + 4;		// Reknu, koli kdat jsem poslal - hlavicka + data
						plus_transfer.item.bCRC = calc_crc(&plus_transfer.all[1], plus_transfer.item.bLen);	// Dopocitam CRC a ulozi

						// Odeslu to do Yody zpatky.
						plus_add_sending_front(&plus_transfer, SHORT_ID_YODA, true, true);

#endif
						break;


						// Vykonava YODA: Device poslal do Yody full + short ID na kontrolu.
						case ID_EXCHANGE_STEP_3:
#if defined(TARGET_BYZANCE_YODAG2)
							PROT_PLUS_ENUM("\n[ENUM] ID_EXCHANGE_STEP_3\n");

							// Pokud se Full ID lisi, je to chyba.
							if(strncmp((char *) incomming_data->item.full_id, (char *) enum_data.full_id, FULL_ID_LENGTH) != 0){
								PROT_PLUS_ENUM("[ENUM][DEV] Nesedi overovane full ID, zahazuju data.\n");
								PROT_PLUS_ENUM("[ENUM][DEV] get=%s, expect=%s\n", incomming_data->item.full_id, enum_data.full_id);
								enum_state = ENUM_STATE_FINISHED;
								plus_state = PLUS_STATE_READY;
								return;
							}

							PROT_PLUS_ENUM("[ENUM][YODA] Yoda zpetne prijal full + short ID=0x%0X.\n", (int16_t)incomming_data->item.short_id);


							// Pripravim si pckt pro odeslani zpatky
							memcpy(temp_enum_pckt.item.full_id, enum_data.full_id, FULL_ID_LENGTH + 1);	// Nakopiruju Full ID
							temp_enum_pckt.item.step = ID_EXCHANGE_STEP_4;		// Jde o DRUHY krok enumerace.
							temp_enum_pckt.item.short_id = enum_data.short_id;	// Zapisu prirazeno short id
							temp_enum_pckt.item.type = 7;						// fixme bez vyznamu

							// Hodim enum. data do struktury plusove vrstvy (vytvorim transfer data object).
							plus_transfer.item.bType = PLUS_TYPE_ENUM;	// Jsou to data enum. vrstvy
							memcpy(plus_transfer.item.data, temp_enum_pckt.all, sizeof(EnumerationStructTypeDef)); // Nakopiruju, co enum. vrstva chce poslat
							plus_transfer.item.bLen = sizeof(EnumerationStructTypeDef) + 4;		// Reknu, koli kdat jsem poslal - hlavicka + data
							plus_transfer.item.bCRC = calc_crc(&plus_transfer.all[1], plus_transfer.item.bLen);	// Dopocitam CRC a ulozi

							// Odeslu to do Device zpatky.
							plus_add_sending_front(&plus_transfer, incomming_data->item.short_id, true, true);

#endif
						break;

						// Vykonava Device: Yoda mu poslal ukoncovaci zpravu.
						case ID_EXCHANGE_STEP_4:
#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)
							PROT_PLUS_ENUM("\n[ENUM] ID_EXCHANGE_STEP_4\n");
							get_full_id(pole);			// Ziskam svoje full ID.

							// Pokud se Full ID lisi, je to chyba.
							if(strncmp((char *) incomming_data->item.full_id, pole, FULL_ID_LENGTH) != 0){
								PROT_PLUS_ENUM("[ENUM][DEV] STEP_4: Nesedi overovane full ID, zahazuju data.\n");
								PROT_PLUS_ENUM("[ENUM][DEV] STEP_4: get=%s, expect=%s\n", incomming_data->item.full_id, pole);
								enum_state = ENUM_STATE_FINISHED;
								plus_state = PLUS_STATE_READY;
								return;
							}

							if(incomming_data->item.short_id != _bus->get_base()->get_my_short_id()){
								PROT_PLUS_ENUM("[ENUM][DEV] STEP_4: Nesedi overovane short ID.\n");
								PROT_PLUS_ENUM("[ENUM][DEV] STEP_4: get=0x%03X, expect=0x%03X\n", incomming_data->item.short_id, _bus->get_base()->get_my_short_id());
								enum_state = ENUM_STATE_FINISHED;
								plus_state = PLUS_STATE_READY;
								return;
							}

							PROT_PLUS("[DEV] Exchange ID FINISHED, DEVICE NEW SHORT ID=0x%03X\n",  _bus->get_base()->get_my_short_id());
							PROT_PLUS("[DEV] >>> Enemurace uspesne ukoncena.\n");
							enum_state = ENUM_STATE_FINISHED;
							plus_state = PLUS_STATE_READY;

							break;
#endif
						default:
							PROT_PLUS_ENUM("[ENUM] ERROR - default case\n\n");
							break;
				}


		}





#if defined(TARGET_BYZANCE_YODAG2)
	/**
	 * Spusteni vynuce enuemrace Device v Yodovi.
	 */
	void exchange_id_force_start(void){
		/*PROT_PLUS("[exchange_id_force_start] entered\n");
		uint8_t data[32];
		BasePcktUnionTypeDef pckt;
		uint32_t pom ;
		long pom_time;

		sprintf((char *) data, EXCHANGE_ID_FORCE_TEXT);
		//create_data_pckt(&pckt, SHORT_ID_BROADCAST, SHORT_ID_YODA, data, strlen((char *) data), 0, TYPE_EXCHANGE_FORCE);



		// Vygeneruju si nahodny cas a pockam.
		for(uint8_t i = 0;	i < EXCHANGE_ID_FORCE_CNT; i++){
			pom = (((rand() % (8 + 2*_psID->uiRepeatCntr)) + 1) << 3);
			PROT_PLUS("[exchange_id_force_start] wait %dms (%d/%d)\n", pom, i, EXCHANGE_ID_FORCE_CNT);
			Thread::wait(pom);

			pom_time = abs((int32_t)((int32_t)_bus->template _protocol->get_timeout_ms() - (int32_t)_bus->template _protocol->_tout->lEnumTime)) > (int32_t)INTEREFACE_FREE_TIME/2;
			if(pom_time == 0){
				IO_BASE_LVL(iobaselvl->write(0);)
				continue;
			}

			_bus->send_pckt(pckt.all, PCKT_SIZE_ALL);

		}

		PROT_PLUS("[exchange_id_force_start] Exit.\n");
*/
	}
#endif




	// ###################################################################################################
	// ###################################################################################################
	// ###
	// ### Prenos binarky
	// ###
	// ###################################################################################################
	// ###################################################################################################

	inline void binary_transfer_state_machine(void){
#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)
		// Pokud prenasim binarku, budu kontrolovat timeout.
		/*if(_p_bin_dev->transfer_in_progress == 1){

			// Kdyz timeout vyprsi, prohlasim to za fail. FIXME neresi se, o jaky typ binarky se jednalo (je to zde natvrdo)
			if(abs((int32_t)((int32_t)_bus->template _protocol->get_timeout_ms() - _p_bin_dev->last_data_rewrite_time)) > BINARY_TRANSFER_TIMEOUT){
				binary_transfer_rx_failed();
			}
		}*/
#endif
	}

	/**
	 * Funkce pro ukonceni prepisu binarky do pameti device. prepise posledni cast z ram do flash a udela restart.
	 * Yoda toto nevyuziva.
	 * @param Pointer na strukturu s daty k prenosu binarky.
	 */
	void binary_transfer_finished(uint8_t binary_type, uint32_t size){
		/*
		BYZANCE_UNUSED_ARG(_p_bin_dev);
#if defined(TARGET_BYZANCE_BUSKITG2)|| defined(TARGET_BYZANCE_WRLSKITG2)

		PROT_PLUS("[binary_transfer_finished] zapisuji posledni cast, volam callback (complete bin size=%dB)\n", _p_bin_dev->uiOffset);
		PROT_PLUS("[binary_transfer_finished] adress=0x%08X, offset=0x%08X, size=%d, uiRewrite=%d\n", INTPART_BACKUP_FIRMWARE,  _p_bin_dev->uiRewrite * ADDR_FLASH_DEVICE_PAGE_SIZE, _p_bin_dev->uiOffset - _p_bin_dev->uiRewrite * ADDR_FLASH_DEVICE_PAGE_SIZE,  _p_bin_dev->uiRewrite);

		char pom = _int_mem->write_data(INTPART_BACKUP_FIRMWARE, _p_bin_dev->uiRewrite * ADDR_FLASH_DEVICE_PAGE_SIZE , (uint8_t *)_p_bin_dev->pcPage, _p_bin_dev->uiOffset - _p_bin_dev->uiRewrite * ADDR_FLASH_DEVICE_PAGE_SIZE, true);

		// Poznamenam si, ze prenos binarky je u konce.
		_p_bin_dev->transfer_in_progress = 0;

		if(_p_bin_dev->uiOffset != _p_bin_dev->uiAllSize) {
			PROT_PLUS("[binary_transfer_finished] Nesedi velikost binarky po prenosu, chyba.");
			return;
		}

		_p_bin_dev->_sender_callback_binary_transfered.call(binary_type, _p_bin_dev->uiAllSize);
#endif
*/
	}



	void binary_transfer_started(int32_t data_len){
		/*
#if defined(TARGET_BYZANCE_BUSKITG2)|| defined(TARGET_BYZANCE_WRLSKITG2)
		_p_bin_dev->transfer_in_progress = 1;
		_p_bin_dev->uiOffset = 0;
		_p_bin_dev->last_data_rewrite_time = _bus->template _protocol->get_timeout_ms();
		_p_bin_dev->uiAllSize = (uint32_t) data_len;
#endif
*/
	}



	/**
	 * Funkce volana odesilatelem binarky (= Yoda) pri selhani prenosu.
	 */
	void binary_transfer_tx_failed(const int16_t device_short_id){
		/*
#if defined(TARGET_BYZANCE_YODAG2)
		PROT_PLUS("SELAHANI PRENOSU BINARKY NA YODOVI\n");

		_p_bin_yoda->updated_failed = true;
		_p_bin_yoda->updated_dev_short_id = device_short_id;
#endif
*/
	}


	/**
	 * Funkce volana prijemce binarky (= Device) pri selhani prenosu.
	 */
	void binary_transfer_rx_failed(void){
		/*
#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)
		char pom;
		int32_t tmp = 0;

		PROT_PLUS("[binary_transfer_failed] Prenos binarky selhal.\n");

		// Do flagu si zapisu, ze binarka se uz neprenasi.
		_p_bin_dev->transfer_in_progress = 0;

		// Do flashky si zapisu nulove hodnoty. Budu tak vedet, ze obsah flashky muze byt nekompletni.
		pom = _int_mem->write_data(INTPART_CONFIG, INTMEM_OFFSET_NEW_FIRMWARE_TYPE, &tmp, INTMEM_SIZEOF_NEW_FIRMWARE_TYPE);
		if(pom != HAL_OK){
			PROT_PLUS("write_data A error = %d)\n", pom);
		}
		// Zapisu si informace o velikosti firmware
		pom = _int_mem->write_data(INTPART_CONFIG, INTMEM_OFFSET_NEW_FIRMWARE_SIZE, &tmp, INTMEM_SIZEOF_NEW_FIRMWARE_SIZE);
		if(pom != HAL_OK){
			PROT_PLUS("write_data B error = %d)\n", pom);
		}
#endif
*/
	}


	/**
	 * Funkce pro prepisu binarky do pameti device, prepisu se cele stranky.
	 * Yoda toto nevyuziva.
	 * @param Pointer na strukturu s daty k prenosu binarky.
	 */
	void binary_transfer_part(void){
		/*
#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)
		// Prevezmu data a nakopiruju si je do bufferu.
		memcpy((void*)(_p_bin_dev->pcPage + (_p_bin_dev->uiOffset - ADDR_FLASH_DEVICE_PAGE_SIZE * _p_bin_dev->uiRewrite)), _bus->template get_base()->get_rx_data(), _bus->template get_base()->get_rx_data_len());
		_p_bin_dev->uiOffset += _bus->template get_base()->get_rx_data_len();	// Tolik Bytu mam v bufferu

		// Aktualizace casu, abych mel prehled, jestli se to kouslo.
		_p_bin_dev->last_data_rewrite_time = _bus->template _protocol->get_timeout_ms();

		for(uint8_t i = 0; i < 6; i++){
			PROT_PLUS("0x%02X, ", _bus->template get_base()->get_rx_data()[i]);
		}
		PROT_PLUS("\n\n");

		PROT_PLUS("[binary_transfer_part] offset=%d, uiRewrite=%d, data_len=%dB\n", _p_bin_dev->uiOffset, _p_bin_dev->uiRewrite, _bus->template get_base()->get_rx_data_len());
		if((_p_bin_dev->uiRewrite != (_p_bin_dev->uiOffset / ADDR_FLASH_DEVICE_PAGE_SIZE))){
			_p_bin_dev->uiRewrite = _p_bin_dev->uiOffset / ADDR_FLASH_DEVICE_PAGE_SIZE;

			PROT_PLUS("[binary_transfer_part] adress=0x%08X, offset=0x%08X, uiRewrite=%d\n", INTPART_BACKUP_FIRMWARE, (_p_bin_dev->uiRewrite - 1) * ADDR_FLASH_DEVICE_PAGE_SIZE, _p_bin_dev->uiRewrite);

			char pom = _int_mem->write_data(INTPART_BACKUP_FIRMWARE, (_p_bin_dev->uiRewrite - 1) * ADDR_FLASH_DEVICE_PAGE_SIZE , (uint8_t *)_p_bin_dev->pcPage, ADDR_FLASH_DEVICE_PAGE_SIZE, true);
			PROT_PLUS("[binary_transfer_part] FLASH write=%d (%s)\n", pom, pom == HAL_OK ? "HAL_OK" : "some error");

			// Prekopiruju si zbytek bokem
			memcpy((uint8_t*)(_p_bin_dev->pcPageTemp), (uint8_t*)(_p_bin_dev->pcPage + ADDR_FLASH_DEVICE_PAGE_SIZE), _p_bin_dev->uiOffset - ADDR_FLASH_DEVICE_PAGE_SIZE * _p_bin_dev->uiRewrite);

			// Vratim na ZACATEK zpatky do hlavniho bufferu
			memcpy((uint8_t*)(_p_bin_dev->pcPage), (uint8_t*)(_p_bin_dev->pcPageTemp), _p_bin_dev->uiOffset - ADDR_FLASH_DEVICE_PAGE_SIZE * _p_bin_dev->uiRewrite);
		}
#endif
*/
	}

};



#endif /* BYZANCE_PROTOCOLPLUS_H_ */
