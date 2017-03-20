/*
 * ProtocolPlus.h
 *
 *  Created on: 6. 9. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLPLUS_H_
#define BYZANCE_PROTOCOLPLUS_H_

#include "DevList.h"
#include "ByzanceCore.h"
#include "ProtocolDefinitions.h"
#include "byzance_debug.h"
#include "devlist_structs.h"

#include "ProtocolBase.h"
#include "ProtocolPlusCore.h"
#include "ProtocolPlusCommon.h"
#include "ProtocolPlusEnum.h"
#include "ProtocolPlusBin.h"
#include "ProtocolPlusBeacon.h"
#include "ProtocolPlusPing.h"

#include "IntMem.h"
#include "intmem_config.h"
#include "error_codes.h"
#include "LedModule.h"
#include "Watchdog.h"

#include "StructRoutines.h"




#define	PLUS_BASE_ATTEMPT_USER				((uint32_t)32)		// Odesilani user dat - kolikrat se Plus vrstva pokusi odeslat transakci pres Base vrstuv nez vyhlasi error (= prevzeti dat Base vrstvou).
#define	PLUS_BASE_ATTEMPT_BIN				((uint32_t)32)		// Odesilani binarky - kolikrat se Plus vrstva pokusi odeslat transakci pres Base vrstuv nez vyhlasi error (= prevzeti dat Base vrstvou).

#define PLUS_SEND_FAILED_USER				((uint32_t)5)		// Kolikrat se zopakuje pokus o odeslani user dat Base vrstvou

#define PROT_PLUS_PCKT_DATA_LEN				(BASE_TRANSACTION_MAX_DATA_LEN - sizeof(PlusHeadStructTypeDef))	// Max. delka dat, co je schopna odejit pres Plus vrstvu.




#ifndef PROT_PLUS_DEBUGGING
#define PROT_PLUS_DEBUGGING_LEVEL			DEBUG_LEVEL_NONE
#endif

#if PROT_PLUS_DEBUGGING
	#if PROT_PLUS_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define PROT_PLUS_LOG(...);			ByzanceLogger::log(__VA_ARGS__);
	#else
		#define PROT_PLUS_LOG(...);			{}
	#endif

	#if PROT_PLUS_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define PROT_PLUS_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define PROT_PLUS_ERROR(...);		{}
	#endif

	#if PROT_PLUS_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define PROT_PLUS_WARNING(...);		ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define PROT_PLUS_WARNING(...);		{}
	#endif

	#if PROT_PLUS_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define PROT_PLUS_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define PROT_PLUS_INFO(...);		{}
	#endif

	#if PROT_PLUS_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define PROT_PLUS_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define PROT_PLUS_DEBUG(...);		{}
	#endif

	#if PROT_PLUS_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define PROT_PLUS_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define PROT_PLUS_TRACE(...);		{}
	#endif

#else
	#define PROT_PLUS_LOG(...);				{}
	#define PROT_PLUS_ERROR(...);			{}
	#define PROT_PLUS_WARNING(...);			{}
	#define PROT_PLUS_INFO(...);			{}
	#define PROT_PLUS_DEBUG(...);			{}
	#define PROT_PLUS_TRACE(...);			{}
#endif



#ifndef PROT_PLUS_STATE_DEBUGGING
#define PROT_PLUS_STATE_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if PROT_PLUS_STATE_DEBUGGING
	#if PROT_PLUS_STATE_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define PROT_PLUS_STATE_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define PROT_PLUS_STATE_LOG(...);		{}
	#endif

	#if PROT_PLUS_STATE_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define PROT_PLUS_STATE_ERROR(...);	ByzanceLogger::error(__VA_ARGS__);
	#else
		#define PROT_PLUS_STATE_ERROR(...);	{}
	#endif

	#if PROT_PLUS_STATE_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define PROT_PLUS_STATE_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define PROT_PLUS_STATE_WARNING(...);	{}
	#endif

	#if PROT_PLUS_STATE_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define PROT_PLUS_STATE_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define PROT_PLUS_STATE_INFO(...);		{}
	#endif

	#if PROT_PLUS_STATE_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define PROT_PLUS_STATE_DEBUG(...);	ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define PROT_PLUS_STATE_DEBUG(...);	{}
	#endif

	#if PROT_PLUS_STATE_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define PROT_PLUS_STATE_TRACE(...);	ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define PROT_PLUS_STATE_TRACE(...);	{}
	#endif

#else
	#define PROT_PLUS_STATE_LOG(...);			{}
	#define PROT_PLUS_STATE_ERROR(...);		{}
	#define PROT_PLUS_STATE_WARNING(...);		{}
	#define PROT_PLUS_STATE_INFO(...);			{}
	#define PROT_PLUS_STATE_DEBUG(...);		{}
	#define PROT_PLUS_STATE_TRACE(...);		{}
#endif








template <class W> class ProtocolPlus: public ProtocolPlusEnum<W>, public ProtocolPlusBin<W>, public ProtocolPlusBeacon<W>, public ProtocolPlusPing<W> {
protected:
	W 														* _bus = NULL;
    Watchdog                                				* _wd = NULL;
	ItfEnum_TypeDef											_my_itf;
	ProtocolPlusCore<W>										_core;

	//AllControlStructTypeDef									plus_all;

    Callback<void(uint8_t *, uint16_t, int16_t)> 			_sender_callback_rx_finished;	// Callback pro MSG zpravy ze Senderu.
    Callback<void(uint8_t *, uint16_t, int16_t)>			_sender_callback_tx_finished;	// Callback pro MSG zpravy ze Senderu.
    Callback<void(uint8_t)> 								_sender_callback_overflow;		// Callback na preteceni bufferu v nizsich vrve.
    Callback<void(uint8_t *, uint16_t, int16_t)> 			_sender_callback_tx_failed;		// Callback pro MSG zpravy ze Senderu.

#if defined(TARGET_BYZANCE_YODAG2)
    ExtMem 													* _ext_mem = NULL;
	//Callback<void(char*)> 								_sender_callback_new_device_found;
	//Callback<void(uint32_t, int16_t, BIN_TYPE)> 			_sender_callback_bin_failed;			// Prenos binarky selhal.
	//Callback<void(void)> 									_sender_callback_beacon_tx_finished;	// Callback po tom, co se dokoncilo poslani beaconu.
	//Callback<void(void)> 									_sender_callback_beacon_tx_failed;
	//Callback<void(void)> 									_sender_callback_enum_tx_failed;
	//Callback<void(void)> 									_sender_callback_ping_tx_finished;	// Callback po tom, co se dokoncilo poslani pingu.
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2)
	IntMem 													* _int_mem = NULL;
	//Callback<void(int16_t)> 								_sender_callback_connection_change;
	//Callback<void(uint8_t)> 								_sender_callback_bin_transfered;		// Prenos binarky byl uspesny dokoncen.
	//Callback<void(uint32_t, uint8_t)> 					_sender_callback_ping_rx_finished;		// Callback po tom, co se dokoncilo prijem pingu.
	Callback<void(uint32_t, uint8_t)> 						_sender_callback_beacon_rx_finished;	// Callback po tom, co se dokoncilo prijem beaconu.
#endif

#if defined(TARGET_BYZANCE_BUSKITG2)
	IntMem 													* _int_mem = NULL;
	//Callback<void(int16_t)> 								_sender_callback_connection_change;
	//Callback<void(uint8_t)> 								_sender_callback_bin_transfered;		// Prenos binarky byl uspesny dokoncen.
	Callback<void(uint32_t, uint8_t)> 						_sender_callback_ping_rx_finished;		// Callback po tom, co se dokoncilo prijem pingu.
#endif






public:
	// Konstruktor
	ProtocolPlus<W>(W *bus, ItfEnum_TypeDef my_itf): ProtocolPlusEnum<W>(), ProtocolPlusBin<W>(), ProtocolPlusBeacon<W>(), ProtocolPlusPing<W>(){
		_bus = bus;
		_my_itf = my_itf;

		_core->plus_all.timer.start();
		_core->plus_all.state = PLUS_STATE_READY;

		_core->plus_all.config_pointer = NULL;
		//_core->plus_all.base_to_plus_flag = false;

		_core->plus_all.config_queue[0].busy = false;
		_core->plus_all.config_queue[1].busy = false;
		_core->plus_all.config_queue[2].busy = false;
		_core->plus_all.config_queue[3].busy = false;
		_core->plus_all.config_queue[4].busy = false;

		_core->plus_all.config_queue[0].data = NULL;
		_core->plus_all.config_queue[1].data = NULL;
		_core->plus_all.config_queue[2].data = NULL;
		_core->plus_all.config_queue[3].data = NULL;
		_core->plus_all.config_queue[4].data = NULL;



		// Pripojim zde definovane posluchace (plus_core_callback_xxx) na udalosti z BASE vrstvy.
		_bus->attach_base_callback_tx_finished(this, &ProtocolPlus::plus_core_callback_tx_finished);
		_bus->attach_base_callback_rx_finished(this, &ProtocolPlus::plus_core_callback_rx_finished);
		_bus->attach_base_callback_overflow(this, &ProtocolPlus::plus_core_callback_overflow);
		_bus->attach_base_callback_tx_failed(this, &ProtocolPlus::plus_core_callback_tx_failed);



		//plus_enum_attach_itf(_my_itf);
		plus_enum_attach_timer(&(_core->plus_all.timer));
		plus_enum_attach_core(&_core);

		//plus_bin_attach_itf(_my_itf);
		plus_bin_attach_timer(&(_core->plus_all.timer));
		plus_bin_attach_core(&_core);

		//plus_beacon_attach_itf(_my_itf);
		plus_beacon_attach_timer(&(_core->plus_all.timer));
		plus_beacon_attach_core(&_core);

		//plus_ping_attach_itf(_my_itf);
		plus_ping_attach_timer(&(_core->plus_all.timer));
		plus_ping_attach_core(&_core);
	};



	/**
	 * Funkce pro odesilani dat ze Senderu. Typicky jde o Msg (MQTT zpravu) jdouci na Device/Yodu.
	 * Tato funkce by mela byt viditelna z vnejsku.
	 */
	int16_t send_user(uint8_t * data, uint32_t data_len, int16_t usShortID){
		PROT_PLUS_TRACE("[PLUS][%s] send_user\n", print_itf(_my_itf));

		// fixme  - tot by se melo presunout do zpracovani v plus_scheduler_run
		/*if(_core->plus_all.state != PLUS_STATE_READY){
			return -100;
		}
		_core->plus_all.state = PLUS_STATE_BUSY_TX;
		PROT_PLUS_TRACE("[PLUS][%s] >>> BUSY TX 2\n", print_itf(_my_itf));*/

		// Beru pouze validni delku dat.
		if(data_len > PROT_PLUS_PCKT_DATA_LEN){
			PROT_PLUS_ERROR("[PLUS][%s] send_data: max data length exceed (%d, max=%d)\n", print_itf(_my_itf), data_len, PROT_PLUS_PCKT_DATA_LEN);
			return -101;
		}

		//Pokud data struktura obsazena, zadna data neprevezmu.
		if(_core->plus_queue_busy(PLUS_TYPE_USER)){
			return -102;
		}

		// Nakopiruju si CISTA odesilana data k sobe.
		memcpy(_core->plus_all.transaction_user.item.data, data, data_len);

		// Vyplnim HLAVICKU PLUS vrstvy.
		_core->plus_all.transaction_user.item.head.item.bType = PLUS_TYPE_USER;
		_core->plus_all.transaction_user.item.head.item.bLen = data_len + sizeof(PlusHeadStructTypeDef);
		_core->plus_all.transaction_user.item.head.item.bCRC = 0;	// todo doplnit crc

		_core->plus_all.user_tx_failed_cntr = 0;

		// Predam pointer na CISTA + PLUS HLAVICKU ke zpracovani.
		return _core->plus_scheduler_add(_core->plus_all.transaction_user.all, data_len + sizeof(PlusHeadStructTypeDef), PLUS_TYPE_USER, usShortID, true, true);
	}





	void state_machine(void){
		//fixme odkomentovat kvuli senderu
		/*_bus->get_base()->state_machine();	// Beh nejnizsi vrstvy protokolu.
		enum_state_machine();				// Beh veci okolo enumerace.
		bin_state_machine();				// Beh veci k prenosu binarky.
		plus_state_machine();				// Beh obecne casti plusove vrstvy*/
	}



	bool is_ready(void){
		if(_bus->get_base()->is_ready()){
			return _core->plus_all.state == PLUS_STATE_READY ? true : false;
		}else {
			return false;
		}
	}



   void attach_watchdog(Watchdog * wd){
        PROT_PLUS_TRACE("[PLUS][%s] attach_watchdog entered\n", print_itf(_my_itf));
        if(wd == NULL){
        	PROT_PLUS_ERROR("[PLUS][%s] attach_watchdog failed\n", print_itf(_my_itf));
            return;
        }
        _wd = wd;

        //fixme odkomentovat kvuli senderu
/*        plus_bin_attach_wd(_wd);
        plus_enum_attach_wd(_wd);
        plus_beacon_attach_wd(_wd);
        plus_ping_attach_wd(_wd);*/
    }



#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	void attach_int_mem(IntMem * int_mem){
		PROT_PLUS_TRACE("[PLUS][%s] attach_int_mem\n", print_itf(_my_itf));
		_int_mem = int_mem;

		//fixme odkomentovat kvuli senderu
		//plus_bin_attach_int_mem(_int_mem);
	}
#endif

#if defined(TARGET_BYZANCE_YODAG2)
	void attach_ext_mem(ExtMem * ext_mem){
		PROT_PLUS_TRACE("[PLUS][%s] attach_ext_mem\n", print_itf(_my_itf));
		_ext_mem = ext_mem;

		//fixme odkomentovat kvuli senderu
		//plus_bin_attach_ext_mem(_ext_mem);
	}
#endif


	// Attach funkce na callbacky nahoru do byzance tridy uz na vytridene udalosti, tj. udalosti zajimave z pohledu byzance tridy.
	template<typename Tloc>
	void attach_sender_callback_rx_finished(Tloc *object, void (Tloc::*member)(uint8_t * data, uint16_t data_len, int16_t src_short_id)){
		_sender_callback_rx_finished.attach(object, member);
	}
	template<typename Tloc>
	void attach_sender_callback_tx_finished(Tloc *object, void (Tloc::*member)(uint8_t * data, uint16_t data_len, int16_t src_short_id)){
		_sender_callback_tx_finished.attach(object, member);
	}
	template<typename Tloc>
	void attach_sender_callback_overflow(Tloc *object, void (Tloc::*member)(uint8_t)) {
		_sender_callback_overflow.attach(object, member);
	}
	template<typename Tloc>
	void attach_sender_callback_tx_failed(Tloc *object, void (Tloc::*member)(uint8_t * data, uint16_t data_len, int16_t dest_short_id)) {
		_sender_callback_tx_failed.attach(object, member);
	}


	// Attach funkce na callbacky od enumeracniho procesu a prenosu binarky.
#if defined(TARGET_BYZANCE_YODAG2)
/*	template<typename Tloc>
	void attach_sender_callback_new_device_found(Tloc *object, void (Tloc::*member)(char *)) {
		_sender_callback_new_device_found.attach(object, member);
	}*/

	/*template<typename Tloc>
	void attach_sender_callback_bin_failed(Tloc *object, void (Tloc::*member)(uint32_t, int16_t, BIN_TYPE)) {
		_sender_callback_bin_failed.attach(object, member);
	}*/

	/*template<typename Tloc>
	void attach_sender_callback_beacon_tx_finished(Tloc *object, void (Tloc::*member)(void)) {
		_sender_callback_beacon_tx_finished.attach(object, member);
	}

	template<typename Tloc>
	void attach_sender_callback_beacon_tx_failed(Tloc *object, void (Tloc::*member)(void)) {
		_sender_callback_beacon_tx_failed.attach(object, member);
	}*/

	/*template<typename Tloc>
	void attach_sender_callback_enum_tx_failed(Tloc *object, void (Tloc::*member)(void)) {
		_sender_callback_enum_tx_failed.attach(object, member);
	}*/


/*	template<typename Tloc>
	void attach_sender_callback_ping_tx_finished(Tloc *object, void (Tloc::*member)(void)) {
		_sender_callback_ping_tx_finished.attach(object, member);
	}*/
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
/*	template<typename Tloc>
	void attach_sender_callback_connection_change(Tloc *object, void (Tloc::*member)(int16_t)) {
		_sender_callback_connection_change.attach(object, member);
	}*/


	/*template<typename Tloc>
	void attach_sender_callback_binary_transfered(Tloc *object, void (Tloc::*member)(uint8_t)) {
		_sender_callback_bin_transfered.attach(object, member);
	}*/

	/*template<typename Tloc>
	void attach_sender_callback_ping_rx_finished(Tloc *object, void (Tloc::*member)(uint32_t, uint8_t)) {
		_sender_callback_ping_rx_finished.attach(object, member);
	}*/
#endif

/*#if defined(TARGET_BYZANCE_WRLSKITG2)
	template<typename Tloc>
	void attach_sender_callback_beacon_rx_finished(Tloc *object, void (Tloc::*member)(uint32_t, uint8_t)) {
		_sender_callback_beacon_rx_finished.attach(object, member);
	}
#endif*/





	// ###################################################################################################
	// ###################################################################################################
	// ###
	// ### Core veci plus vrstvy
	// ###
	// ###################################################################################################
	// ###################################################################################################
	inline void plus_state_machine(void){
		int16_t pom;

#ifdef template_pryc
		// Mam co odesilat? Az uz predane z vyssi vrstvy nebo pozadavek z PLUSka (binarka, enumerace).
		// Zaporne cislo znaci, ze neni co odesilat a mohu tuto vetev preskocit.
		if((plus_scheduler_run() >= 0)){// && (_core->plus_all.state ==  PLUS_STATE_READY)){
			PROT_PLUS_DEBUG("[PLUS][%s] ---------------- plus_state_machine ----------------\n", print_itf(_my_itf));

			// Zkusim to poslat a uvidim, jestli mela BASE vrstva volno.
			pom = _bus->template send_data(
					_core->plus_all.config_pointer->data,
					_core->plus_all.config_pointer->data_len,
					_core->plus_all.config_pointer->short_id,
					_core->plus_all.config_pointer->multiple,
					_core->plus_all.config_pointer->need_ack,
					_core->plus_all.config_pointer->tid);


			// Povedlo se odeslani? Ano, kladna TID cisla jsou v poradku.
			if(pom >= 0){
				PROT_PLUS_DEBUG("[PLUS][%s] Odeslano do base.. TID=%d\n", print_itf(_my_itf), (int16_t) pom);
				_core->plus_all.state = PLUS_STATE_BUSY_TX;
				PROT_PLUS_TRACE("[PLUS][%s] >>> BUSY TX 100\n", print_itf(_my_itf));

				_core->plus_all.config_pointer->busy = false;		// Oznacim dany pozadavek za vyrizeny.
			}else{
				PROT_PLUS_ERROR("[PLUS][%s] Obsazeno.. ERR=%d, type=%d\n", print_itf(_my_itf), (int16_t) pom, (int) _core->plus_all.config_pointer->type);


				// Pokud je problemem prekroceni max. velikost, vyradim zpravu z fronty rovnou. Jine problemy by mely zmizet po case sami.
				if(pom == PROT_BASE_SEND_MAX_DATA_LEN){
					PROT_PLUS_ERROR("[PLUS][%s] send_data: max data length exceed (%d, max=%d)\n", print_itf(_my_itf), _core->plus_all.config_pointer->data_len, BASE_TRANSACTION_MAX_DATA_LEN );
				} else {
					// Pokud timeout jeste nevyprsel, nebudu zpravu predavat do procesu opakovaneho vysilani (nize).
					if(!(timeout_expired(_core->plus_all.timer.read_ms(), _core->plus_all.config_pointer->timeout, 1000))){
						//PROT_PLUS_ERROR("[PLUS][%s] TIMEOUT QUEUE time now = %d, old time = %d\n", print_itf(_my_itf), _core->plus_all.timer.read_ms(), _core->plus_all.config_pointer->timeout);
						Thread::wait(5);
						return;
					}
					PROT_PLUS_ERROR("[PLUS][%s] TIMEOUT QUEUE time now = %d, old time = %d - VYPRSEL, porkacuju\n", print_itf(_my_itf), _core->plus_all.timer.read_ms(), _core->plus_all.config_pointer->timeout);
					_core->plus_all.config_pointer->timeout = _core->plus_all.timer.read_ms();
				}

				// Debugovaci vypis typu zpracovavanych dat.
				// print_data_type(_core->plus_all.config_pointer->type);

				// Podle typu dat se postavim k opakovanemu cekani.
				switch(_core->plus_all.config_pointer->type){
					case PLUS_TYPE_USER:

						PROT_PLUS_ERROR("[PLUS][%s] PLUS_TYPE_USER %d/%d.\n\n", print_itf(_my_itf), _core->plus_all.base_to_plus_cntr, PLUS_BASE_ATTEMPT_USER);
						// Inkrementuju pocitadlo cekacich pokus (mazano je ve fci, ktera nastavuje flag plus_send).
						_core->plus_all.base_to_plus_cntr++;

						// Pokud vyprsel pocet pokuso cekani, resim to. Jinak vyskakuji ze stavove masiny a budu to zkouset znovu v pristim behu.
						// Zaroven zavolam callback vyse, ptz se to nepovedlo.
						if(_core->plus_all.base_to_plus_cntr > PLUS_BASE_ATTEMPT_USER){
							PROT_PLUS_ERROR("[PLUS][%s] Nepovedlo se odeslat data (base stale obsazeno, %d).\n\n", print_itf(_my_itf), _core->plus_all.base_to_plus_cntr);
							if(_sender_callback_tx_failed){
								// fixme prvni parametr a jeho validnost?
								_sender_callback_tx_failed.call(_core->plus_all.config_pointer->data, (uint16_t) _core->plus_all.config_pointer->data_len, _core->plus_all.config_pointer->short_id);
							}
							_core->plus_all.config_pointer->busy = false;
						    _core->plus_all.state = PLUS_STATE_READY;
							PROT_PLUS_TRACE("[PLUS][%s] >>> READY 2\n", print_itf(_my_itf));
						}
						break;

					case PLUS_TYPE_ENUM:
#if defined(TARGET_BYZANCE_YODAG2)
						// Cokoliv, co se Yodovi nepovede pri enuemraci poslat, nebudu resit. Necham Device to zopakovat a bude klid.
						_core->plus_all.config_pointer->busy = false;
						_core->plus_all.state = PLUS_STATE_READY;
						PROT_PLUS_TRACE("[PLUS][%s] >>> READY 4 B\n", print_itf(_my_itf));
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
						PROT_PLUS_ENUM_ERROR("[PLUS][%s] Obsazeno.. enumerace, kaslat na to.\n", print_itf(_my_itf));
						// Zrusim enumeracni pokusu
						plus_enum_process_failed_operation();		// Fce enum_state_machine() se o dalsi pokus postara sama.
						_core->plus_all.config_pointer->busy = false;		// Uz nechci nic posilat.
						_core->plus_all.state = PLUS_STATE_READY;			// FIXME  ma to tady byt? nove jsem to sem pridal 05012017
						PROT_PLUS_TRACE("[PLUS][%s] >>> READY 4\n", print_itf(_my_itf));
#endif
						break;

					case PLUS_TYPE_BIN:
#if defined(TARGET_BYZANCE_YODAG2)
						// Inkrementuju pocitadlo cekacich pokus (mazano je ve fci, ktera nastavuje flag plus_send).
						_core->plus_all.base_to_plus_cntr++;

						// Pokud vyprsel pocet pokuso cekani, resim to. Jinak vyskakuji ze stavove masiny a budu to zkouset znovu v pristim behu.
						// Zde NEVOLAM callback vyse, ale oblouzi si to prenos binarky sam.
						if(_core->plus_all.base_to_plus_cntr > PLUS_BASE_ATTEMPT_BIN){
							PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] Nepovedlo se odeslat data (base stale obsazeno, %d).\n\n", print_itf(_my_itf), _core->plus_all.base_to_plus_cntr);
							_core->plus_all.config_pointer->busy = false;
							plus_bin.y.wait_for_base = false;	// Base vrstva dokoncila prenos balicku, PLUSko muze zacit s dalsim balickem.
						}
#endif
						break;
					case PLUS_TYPE_BEACON:
						_core->plus_all.config_pointer->busy = false;
						plus_beacon_callback_tx_failed();

						PROT_PLUS_TRACE("[PLUS][%s] >>> READY 5\n", print_itf(_my_itf));
						break;
					case PLUS_TYPE_PING:
						_core->plus_all.config_pointer->busy = false;

						plus_ping_callback_tx_failed();
						PROT_PLUS_TRACE("[PLUS][%s] >>> READY 6\n", print_itf(_my_itf));
						break;
					default:
						PROT_PLUS_ERROR("[PLUS][%s] ERROR - neplatny data typ A (%d)\n\n", print_itf(_my_itf), _core->plus_all.config_pointer->type);
				}
			}

		}

	}




	// Fce je volana z BASE vrtvy.
	void plus_core_callback_tx_finished(const PureTxDataStructTypeDef * tx_data){
		PROT_PLUS_TRACE("[PLUS][%s]  ***plus_core_callback_TX_finished***\n", print_itf(_my_itf));
		PROT_PLUS_DEBUG("[PLUS][%s] PureTxData: :len=%dB, dest_id=0x%03X, TID=%d\n", print_itf(_my_itf), tx_data->data_len, tx_data->dest_short_id, tx_data->tid);

		CommonTransactionStructTypeDef * loc = (CommonTransactionStructTypeDef *)tx_data->data;
		PROT_PLUS_DEBUG("[PLUS][%s] TransferAll: crc=0x%02X, len=%d, type=%d\n", print_itf(_my_itf), loc->item.bCRC, loc->item.bLen, loc->item.bType);

		// Vytahnu si typ dat a podle toho pokracuju dal.
		switch(loc->item.bType){
			case PLUS_TYPE_USER:
				plus_user_callback_tx_finished(tx_data);
				break;
			case PLUS_TYPE_ENUM:
				plus_enum_callback_tx_finished((EnumTransactionStructTypeDef *)loc->all);
				break;
			case PLUS_TYPE_BIN:
				PROT_PLUS_BIN_INFO("[PLUS][%s][BIN] Tx finished: len=%dB, TID=%d\n", print_itf(_my_itf), tx_data->data_len, tx_data->tid);
				plus_bin_callback_tx_finished(NULL);
				break;
			case PLUS_TYPE_BEACON:
				plus_beacon_callback_tx_finished();
				break;
			case PLUS_TYPE_PING:
				plus_ping_callback_tx_finished();
				break;
			default:
				PROT_PLUS_ERROR("[PLUS][%s] ERROR - neplatny data typ B (%d)\n\n", print_itf(_my_itf), loc->item.bType);
		}

#endif
	}




	// Fce je volana z BASE vrtvy.
	void plus_core_callback_rx_finished(PureRxDataStructTypeDef * rx_data){
		PROT_PLUS_TRACE("[PLUS][%s] ***plus_callback_RX_finished***\n", print_itf(_my_itf));
		PROT_PLUS_DEBUG("[PLUS][%s] PureRxData: :len=%dB, src_id=0x%03X, TID=%03d, picked=%d, time=%d\n", print_itf(_my_itf), rx_data->data_buff_filled, rx_data->src_short_id, rx_data->tid, rx_data->picked_up, rx_data->time);
#ifdef template_pryc
		_core->plus_all.state = PLUS_STATE_BUSY_RX;	// Reknu si, ze prijimam.
		PROT_PLUS_TRACE("[PLUS][%s] >>> RX 7\n", print_itf(_my_itf));

		CommonTransactionStructTypeDef * loc = (CommonTransactionStructTypeDef *)rx_data->data;
		PROT_PLUS_DEBUG("[PLUS][%s] TransferAll: crc=0x%02X, len=%d, type=%dB\n", print_itf(_my_itf), loc->item.bCRC, loc->item.bLen, loc->item.bType);

		// Vytahnu si typ dat a podle toho pokracuju dal.
		switch(loc->item.bType){
			case PLUS_TYPE_USER:
				plus_user_callback_rx_finished(rx_data);
				break;
			case PLUS_TYPE_ENUM:
				plus_enum_callback_rx_finished((EnumTransactionStructTypeDef *)loc->all);
				break;
			case PLUS_TYPE_BIN:
				PROT_PLUS_BIN_INFO("\n");
				PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] RX finished: TID=%d\n", print_itf(_my_itf), rx_data->tid);
				plus_bin_callback_rx_finished((BinTransactionStructTypeDef *)loc->all);
				break;
			case PLUS_TYPE_BEACON:
				plus_beacon_callback_rx_finished((ServiceTransactionStructTypeDef *)loc->all);
				break;
			case PLUS_TYPE_PING:
				plus_ping_callback_rx_finished((ServiceTransactionStructTypeDef *)loc->all);
				break;
			default:
				_core->plus_all.state = PLUS_STATE_READY;
				PROT_PLUS_TRACE("[PLUS][%s] >>> READY 8\n", print_itf(_my_itf));
				PROT_PLUS_ERROR("[PLUS][%s] ERROR - neplatny data typ C (%d)\n", print_itf(_my_itf), loc->item.bType);
		}
#endif

		// Data jsem si vyzvedl
		rx_data->picked_up = PICKED_UP_STATES_DATA_PICKED;

	}

	// Fce je volana z BASE vrtvy.
	void plus_core_callback_tx_failed(const PureTxDataStructTypeDef * tx_data){
		PROT_PLUS_TRACE("[PLUS][%s] Tx failed\n", print_itf(_my_itf));
		PROT_PLUS_DEBUG("[PLUS][%s] PureTxData: :len=%dB, dest_id=0x%03X, TID=%d\n", print_itf(_my_itf), tx_data->data_len, tx_data->dest_short_id, tx_data->tid);

#ifdef template_pryc
		CommonTransactionStructTypeDef * loc = (CommonTransactionStructTypeDef *)tx_data->data;
		PROT_PLUS_DEBUG("[PLUS][%s] TransferAll: crc=0x%02X, len=%d, type=%dB\n", print_itf(_my_itf), loc->item.bCRC, loc->item.bLen, loc->item.bType);

		// Vytahnu si typ dat a podle toho pokracuju dal.
		switch(loc->item.bType){
			case PLUS_TYPE_USER:
				plus_user_callback_tx_failed(tx_data);
				break;
			case PLUS_TYPE_BIN:
				PROT_PLUS_BIN_INFO("\n[PLUS][%s][BIN] Tx Failed: len=%dB, TID=%d\n", print_itf(_my_itf), tx_data->data_len, tx_data->tid);
				plus_bin_callback_tx_failed();
				break;
			case PLUS_TYPE_ENUM:
				plus_enum_callback_tx_failed();
				break;
			case PLUS_TYPE_BEACON:
				plus_beacon_callback_tx_failed();
				break;
			case PLUS_TYPE_PING:
				plus_ping_callback_tx_failed();
				break;
			default:
				PROT_PLUS_ERROR("[PLUS][%s] ERROR - neplatny data typ D (%d)\n", print_itf(_my_itf), loc->item.bType);
				_core->plus_all.state = PLUS_STATE_READY;
				PROT_PLUS_TRACE("[PLUS][%s] >>> READY 9\n", print_itf(_my_itf));
		}
#endif
	}


	// Fce je volana z BASE vrtvy.
	void plus_core_callback_overflow(void){
		// Toto by se nemelo nikdy stat, ptz kazdy RxFinished callback data hnedka vyzvedne, zpracuje a vymaze flag.
		PROT_PLUS_TRACE("[PLUS][%s] overflow: v BASE pretekl RX buffer - nestihla se vyzvednou data prenesena protokolem.\n\n");
		if(_sender_callback_overflow){
			_sender_callback_overflow.call(OVERFLOW_ERR_PLUS_LVL);	// Overflow pochazi z nizsi vrstvy protokolu (BASE/PLUS).
		}
	}




	// ###################################################################################################
	// ###################################################################################################
	// ###
	// ### User data (MQTT msg) zprostedkovana nadrazenym Senderem
	// ###
	// ###################################################################################################
	// ###################################################################################################
	void plus_user_callback_rx_finished(PureRxDataStructTypeDef * rx_data){
		PROT_PLUS_TRACE("[PLUS][%s] Rx finished\n", print_itf(_my_itf));;

		CommonTransactionStructTypeDef * loc = (CommonTransactionStructTypeDef *)rx_data->data;
		if(_sender_callback_rx_finished){
			_sender_callback_rx_finished.call(loc->item.data, (uint16_t)loc->item.bLen, rx_data->src_short_id);	// Zavolam callback nahoru.
		}
		_core->plus_all.state = PLUS_STATE_READY;
		PROT_PLUS_TRACE("[PLUS][%s] >>> READY 10\n", print_itf(_my_itf));
	}


	void plus_user_callback_tx_finished(const PureTxDataStructTypeDef * tx_data){
		PROT_PLUS_TRACE("[PLUS][%s] Tx finished\n", print_itf(_my_itf));
		if(_sender_callback_tx_finished){
			_sender_callback_tx_finished.call(((CommonTransactionStructTypeDef *)tx_data)->item.data,
					(uint16_t) ((CommonTransactionStructTypeDef *)tx_data)->item.bLen,
					(int16_t) tx_data->dest_short_id);	// Zavolam callback nahoru
		}
		_core->plus_all.state = PLUS_STATE_READY;
		PROT_PLUS_TRACE("[PLUS][%s] >>> READY 11\n", print_itf(_my_itf));
	}


	void plus_user_callback_tx_failed(const PureTxDataStructTypeDef * tx_data){
		PROT_PLUS_TRACE("\n[PLUS][%s] Tx failed - user (%d/%d)\n", print_itf(_my_itf), _core->plus_all.user_tx_failed_cntr, PLUS_SEND_FAILED_USER);

#ifdef template_pryc
		// Pri prenosu USER dat (tj. MQTT zprava) doslo k chybe a cela zprava se nedorucila.
		// Po nevydarenem odeslani to zkusim jeste znovu a az pak to hlasim nahoru jako chybu.
		if(_core->plus_all.user_tx_failed_cntr < PLUS_SEND_FAILED_USER){
			Thread::wait(TIMEOUT_BUS_IDLE + (rand() % 25));
			//_core->plus_all.config_pointer->busy = false;
			//int16_t tid = plus_scheduler_add(_core->plus_all.config_pointer->data, _core->plus_all.config_pointer->data_len, _core->plus_all.config_pointer->type, _core->plus_all.config_pointer->short_id, _core->plus_all.config_pointer->multiple, _core->plus_all.config_pointer->need_ack);

			//int16_t tid = plus_scheduler_add(_core->plus_all.config_queue[PLUS_TYPE_USER].data, _core->plus_all.config_queue[PLUS_TYPE_USER].data_len, PLUS_TYPE_USER, _core->plus_all.config_queue[PLUS_TYPE_USER].short_id, _core->plus_all.config_queue[PLUS_TYPE_USER].multiple, _core->plus_all.config_queue[PLUS_TYPE_USER].need_ack);


			int16_t tid = plus_scheduler_add(tx_data->data, (int16_t)tx_data->data_len, PLUS_TYPE_USER, tx_data->dest_short_id, false, tx_data->need_ack);


			_core->plus_all.user_tx_failed_cntr++;
			PROT_PLUS_INFO("[PLUS][%s] OPAKUJI CELOU TRANSAKCI ZNOVU (%d/%d), TID=%d %s\n", print_itf(_my_itf), _core->plus_all.user_tx_failed_cntr, PLUS_SEND_FAILED_USER, tid, tid > 0 ? "" : "___ chyba v TID___");
			return;
		}

		// Bohuzel se mi to ani opakovane nepovedlo dorucit, nahlasim problem nahoru.
		CommonTransactionStructTypeDef * loc = (CommonTransactionStructTypeDef *)tx_data->data;

		if(_sender_callback_tx_failed){
			_sender_callback_tx_failed.call(loc->item.data, loc->item.bLen, tx_data->dest_short_id);
		}
		_core->plus_all.state = PLUS_STATE_READY;	// Uvolnim PLUS vrstvu k dalsimu prenosu.
		PROT_PLUS_TRACE("[PLUS][%s] >>> READY 12\n", print_itf(_my_itf));
#endif
	}




	// ###################################################################################################
	// ###################################################################################################
	// ###
	// ### Getters, setters, debug, other
	// ###
	// ###################################################################################################
	// ###################################################################################################
	void print_ready(void){
#ifdef template_pryc
		PROT_PLUS_STATE_INFO("[PLUS][%s] plus_state=%d,  ", print_itf(_my_itf), _core->plus_all.state);
		PROT_PLUS_STATE_INFO("bin_state=%d,  ", plus_bin.state);
		PROT_PLUS_STATE_INFO("enum_state=%d,  ", plus_enum.state);
		PROT_PLUS_STATE_INFO("base is_ready=%s\n", _bus->get_base()->is_ready() ? "TRUE" : "FALSE");
#endif
	}


	inline PLUS_STATE getPlusState() const {
		return _core->plus_all.state;
	}
};



#endif /* BYZANCE_PROTOCOLPLUS_H_ */
