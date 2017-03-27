/*
 * ProtocolPlus.cpp
 *
 *  Created on: 20. 3. 2017
 *      Author: Viktor
 */

#include "ProtocolPlus.h"
#include "ProtocolPlusCore.h"





	ProtocolPlus::ProtocolPlus(ProtocolBase * base){
		_base = base;								// Ulozim si pointer na base vrstu.
		_my_itf = _base->get_my_itf();				// Ulozim si infomraico interface

		_mutex = new Mutex();

		_core = new ProtocolPlusCore(_base);		// Vytvorim core objekt, core primo obsluhuje base vrstvu.
		_user = new ProtocolPlusUser(_base, _core); // Vytvorim user vrstvu pro odesilani msgs

		// Z Plus Core vrstvy skacu do mistnich funkci, kde data rozdelim mezi moduly (user/bin/enum/..).
		_core->attach_plus_core_callback_rx_finished(this, &ProtocolPlus::plus_callback_rx_finished);
		_core->attach_plus_core_callback_tx_finished(this, &ProtocolPlus::plus_callback_tx_finished);
		_core->attach_plus_core_callback_tx_failed(this, &ProtocolPlus::plus_callback_tx_failed);
		_core->attach_plus_core_callback_overflow(this, &ProtocolPlus::plus_callback_overflow);

		// Plus User modul (MSG/MQTT zpravy) si chteji povidat ven, na udalosti tohoto mudulu reaguji taky.
		_user->attach_plus_user_callback_rx_finished(this, &ProtocolPlus::plus_user_callback_rx_finished);
		_user->attach_plus_user_callback_tx_finished(this, &ProtocolPlus::plus_user_callback_tx_finished);
		_user->attach_plus_user_callback_tx_failed(this, &ProtocolPlus::plus_user_callback_tx_failed);


		/*_user->attach_plus_user_callback_tx_finished(this, &ProtocolPlus::plus_user_callback_tx_failed);
		_user->attach_plus_user_callback_tx_failed(this, &ProtocolPlus::plus_user_callback_tx_failed);
		_user->attach_plus_user_callback_overflow(this, &ProtocolPlus::plus_user_callback_overflow);*/
	};


	void ProtocolPlus::plus_user_callback_rx_finished(const uint8_t * data, const uint16_t data_len, const int16_t short_id){
		_public_plus_user_callback_rx_finished.call(data, data_len,short_id);
	}

	void ProtocolPlus::plus_user_callback_tx_finished(const uint8_t * data, const uint16_t data_len, const int16_t short_id){
		_public_plus_user_callback_tx_finished.call(data, data_len,short_id);
	}

	void ProtocolPlus::plus_user_callback_tx_failed(const uint8_t * data, const uint16_t data_len, const int16_t short_id){
		_public_plus_user_callback_tx_failed.call(data, data_len,short_id);
	}



	void ProtocolPlus::state_machine(void){
		_core->state_machine();			// Volani Plus Core vrstvy pluska (vcetne Base vrstvy)

		/*_bus->get_base()->state_machine();	// Beh nejnizsi vrstvy protokolu.
		enum_state_machine();				// Beh veci okolo enumerace.
		bin_state_machine();				// Beh veci k prenosu binarky.
		plus_state_machine();				// Beh obecne casti plusove vrstvy*/
	}




	int16_t ProtocolPlus::send_user(uint8_t * data, uint32_t data_len, int16_t dest_short_id){
		return _user->send_user(data, data_len, dest_short_id);
	}

	uint32_t ProtocolPlus::lock(uint32_t t){
		return (uint32_t) _mutex->lock(t);
	}

	uint32_t ProtocolPlus::unlock(void){
		return (uint32_t) _mutex->unlock();
	}




	// Fce je volana z PLUS CORE vrtvy.
	void ProtocolPlus::plus_callback_tx_finished(const PureTxDataStructTypeDef * tx_data){
		PROT_PLUS_TRACE("[PLUS][%s][+] plus_callback_TX_finished:\n", print_itf(*_my_itf));
		PROT_PLUS_DEBUG("[PLUS][%s][+] PureTxData: :len=%dB, dest_id=0x%03X, TID=%d\n", print_itf(*_my_itf), tx_data->data_len, tx_data->dest_short_id, tx_data->tid);

		CommonTransactionStructTypeDef * loc = (CommonTransactionStructTypeDef *)tx_data->data;
		PROT_PLUS_DEBUG("[PLUS][%s][+] TransferAll: crc=0x%02X, len=%d, type=%d\n", print_itf(*_my_itf), loc->item.bCRC, loc->item.bLen, loc->item.bType);

		// Vytahnu si typ dat a podle toho pokracuju dal.
		switch(loc->item.bType){
			case PLUS_TYPE_USER:
				_user->plus_user_callback_tx_finished(tx_data);
				//_core->_plus_core.state = PLUS_STATE_READY;
				PROT_PLUS_USER_TRACE("[PLUS][%s][+] >>> READY 10\n", print_itf(*_my_itf));
				break;
			case PLUS_TYPE_ENUM:
				//plus_enum_callback_tx_finished((EnumTransactionStructTypeDef *)loc->all);
				break;
			case PLUS_TYPE_BIN:
				//PROT_PLUS_BIN_INFO("[PLUS][%s][+][BIN] Tx finished: len=%dB, TID=%d\n", print_itf(*_my_itf), tx_data->data_len, tx_data->tid);
				//plus_bin_callback_tx_finished(NULL);
				break;
			case PLUS_TYPE_BEACON:
				//plus_beacon_callback_tx_finished();
				break;
			case PLUS_TYPE_PING:
				//plus_ping_callback_tx_finished();
				break;
			default:
				PROT_PLUS_ERROR("[PLUS][%s][+] ERROR - neplatny data typ B (%d)\n\n", print_itf(*_my_itf), loc->item.bType);
		}
	}




	// Fce je volana z PLUS CORE vrtvy.
	void ProtocolPlus::plus_callback_rx_finished(PureRxDataStructTypeDef * rx_data){
		PROT_PLUS_TRACE("[PLUS][%s][+] plus_callback_RX_finished:\n", print_itf(*_my_itf));
		PROT_PLUS_DEBUG("[PLUS][%s][+] PureRxData: :len=%dB, src_id=0x%03X, TID=%03d, picked=%d, time=%d\n", print_itf(*_my_itf), rx_data->data_buff_filled, rx_data->src_short_id, rx_data->tid, rx_data->picked_up, rx_data->time);

		//_core->_plus_core.state = PLUS_STATE_BUSY_RX;	// Reknu si, ze prijimam.
		PROT_PLUS_TRACE("[PLUS][%s][+] >>> RX 7\n", print_itf(*_my_itf));

		CommonTransactionStructTypeDef * loc = (CommonTransactionStructTypeDef *)rx_data->data;
		PROT_PLUS_DEBUG("[PLUS][%s][+] TransferAll: crc=0x%02X, len=%d, type=%dB\n", print_itf(*_my_itf), loc->item.bCRC, loc->item.bLen, loc->item.bType);

		// Vytahnu si typ dat a podle toho pokracuju dal.
		switch(loc->item.bType){
			case PLUS_TYPE_USER:
				_user->plus_user_callback_rx_finished(rx_data);
				//_core->_plus_core.state = PLUS_STATE_READY;
				PROT_PLUS_USER_TRACE("[PLUS][%s][+] >>> READY 11\n", print_itf(*_my_itf));
				break;
			case PLUS_TYPE_ENUM:
				//plus_enum_callback_rx_finished((EnumTransactionStructTypeDef *)loc->all);
				break;
			case PLUS_TYPE_BIN:
				//PROT_PLUS_BIN_INFO("\n");
				//PROT_PLUS_BIN_DEBUG("[PLUS][%s][+][BIN] RX finished: TID=%d\n", print_itf(*_my_itf), rx_data->tid);
				//plus_bin_callback_rx_finished((BinTransactionStructTypeDef *)loc->all);
				break;
			case PLUS_TYPE_BEACON:
				//plus_beacon_callback_rx_finished((ServiceTransactionStructTypeDef *)loc->all);
				break;
			case PLUS_TYPE_PING:
				//plus_ping_callback_rx_finished((ServiceTransactionStructTypeDef *)loc->all);
				break;
			default:
				//_core->_plus_core.state = PLUS_STATE_READY;
				PROT_PLUS_TRACE("[PLUS][%s][+] >>> READY 8\n", print_itf(*_my_itf));
				PROT_PLUS_ERROR("[PLUS][%s][+] ERROR - neplatny data typ C (%d)\n", print_itf(*_my_itf), loc->item.bType);
		}

		// Data jsem si vyzvedl
		rx_data->picked_up = PICKED_UP_STATES_DATA_PICKED;

	}

	// Fce je volana z PLUS CORE vrtvy.
	void ProtocolPlus::plus_callback_tx_failed(const PureTxDataStructTypeDef * tx_data){
		PROT_PLUS_TRACE("[PLUS][%s][+] plus_callback_tx_failed\n", print_itf(*_my_itf));
		PROT_PLUS_DEBUG("[PLUS][%s][+] PureTxData: :len=%dB, dest_id=0x%03X, TID=%d\n", print_itf(*_my_itf), tx_data->data_len, tx_data->dest_short_id, tx_data->tid);

		CommonTransactionStructTypeDef * loc = (CommonTransactionStructTypeDef *)tx_data->data;
		PROT_PLUS_DEBUG("[PLUS][%s][+] TransferAll: crc=0x%02X, len=%d, type=%dB\n", print_itf(*_my_itf), loc->item.bCRC, loc->item.bLen, loc->item.bType);

		// Vytahnu si typ dat a podle toho pokracuju dal.
		switch(loc->item.bType){
			case PLUS_TYPE_USER:
				//_user->plus_user_callback_tx_failed(tx_data);
				break;
			case PLUS_TYPE_BIN:
				//PROT_PLUS_BIN_INFO("\n[PLUS][%s][+][BIN] Tx Failed: len=%dB, TID=%d\n", print_itf(*_my_itf), tx_data->data_len, tx_data->tid);
				//plus_bin_callback_tx_failed();
				break;
			case PLUS_TYPE_ENUM:
				//plus_enum_callback_tx_failed();
				break;
			case PLUS_TYPE_BEACON:
				//plus_beacon_callback_tx_failed();
				break;
			case PLUS_TYPE_PING:
				//plus_ping_callback_tx_failed();
				break;
			default:
				PROT_PLUS_ERROR("[PLUS][%s][+] ERROR - neplatny data typ D (%d)\n", print_itf(*_my_itf), loc->item.bType);
				//_core->_plus_core.state = PLUS_STATE_READY;
				PROT_PLUS_TRACE("[PLUS][%s][+] >>> READY 9\n", print_itf(*_my_itf));
		}
	}


	// Fce je volana z PLUS CORE vrtvy.
	void ProtocolPlus::plus_callback_overflow(void){
		// Toto by se nemelo nikdy stat, ptz kazdy RxFinished callback data hnedka vyzvedne, zpracuje a vymaze flag.
		PROT_PLUS_TRACE("[PLUS][%s][+] plus_callback_overflow: v BASE pretekl RX buffer - nestihla se vyzvednou data prenesena protokolem.\n\n", print_itf(*_my_itf));
		/*if(_sender_callback_overflow){
			_sender_callback_overflow.call(OVERFLOW_ERR_PLUS_LVL);	// Overflow pochazi z nizsi vrstvy protokolu (BASE/PLUS).
		}*/
	}




	void ProtocolPlus::plus_callback_rejected_by_base(const AllTransactionConfigStructTypeDef * tx_transaction){
		PROT_PLUS_CORE_ERROR("[PLUS][%s][+][C] Doimplementovat plus_core_callback_rejected_by_base.\n\n", print_itf(*_my_itf));

#ifdef erertrtret
		// Podle typu dat se postavim k opakovanemu cekani.
		switch(tx_transaction->type){
			case PLUS_TYPE_USER:

				PROT_PLUS_CORE_ERROR("[PLUS][%s][+][C] PLUS_TYPE_USER %d/%d.\n\n", print_itf(*_my_itf), _plus_core.base_to_plus_cntr, PLUS_BASE_ATTEMPT_USER);
				// Inkrementuju pocitadlo cekacich pokus (mazano je ve fci, ktera nastavuje flag plus_send).
				_plus_core.base_to_plus_cntr++;
				break;	//todo break vymazat kdyz smazu #ifdef rrrrr

//#ifdef fdgfgf
				// Pokud vyprsel pocet pokuso cekani, resim to. Jinak vyskakuji ze stavove masiny a budu to zkouset znovu v pristim behu.
				// Zaroven zavolam callback vyse, ptz se to nepovedlo.
				if(_plus_core.base_to_plus_cntr > PLUS_BASE_ATTEMPT_USER){
					PROT_PLUS_CORE_ERROR("[PLUS][%s][+][C] Nepovedlo se odeslat data (base stale obsazeno, %d).\n\n", print_itf(*_my_itf), _plus_core.base_to_plus_cntr);
					/*if(plus_callback_tx_failed){
						// fixme prvni parametr a jeho validnost?
						plus_callback_tx_failed.call(_plus_core.config_pointer->data, (uint16_t) _plus_core.config_pointer->data_len, _plus_core.config_pointer->short_id);
					}*/
					_plus_core.config_pointer->busy = false;
				    _plus_core.state = PLUS_STATE_READY;
					PROT_PLUS_CORE_TRACE("[PLUS][%s][+][C] >>> READY 2\n", print_itf(*_my_itf));
				}
//#endif
				break;



			case PLUS_TYPE_ENUM:
#if defined(TARGET_BYZANCE_YODAG2)
				// Cokoliv, co se Yodovi nepovede pri enuemraci poslat, nebudu resit. Necham Device to zopakovat a bude klid.
				_plus_core.config_pointer->busy = false;
				_plus_core.state = PLUS_STATE_READY;
				PROT_PLUS_CORE_TRACE("[PLUS][%s][+][C] >>> READY 4 B\n", print_itf(*_my_itf));
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
				PROT_PLUS_CORE_ENUM_ERROR("[PLUS][%s][+][C] Obsazeno.. enumerace, kaslat na to.\n", print_itf(*_my_itf));
				// Zrusim enumeracni pokusu
				plus_enum_process_failed_operation();		// Fce enum_state_machine() se o dalsi pokus postara sama.
				_plus_core.config_pointer->busy = false;		// Uz nechci nic posilat.
				_plus_core.state = PLUS_STATE_READY;			// FIXME  ma to tady byt? nove jsem to sem pridal 05012017
				PROT_PLUS_CORE_TRACE("[PLUS][%s][+][C] >>> READY 4\n", print_itf(*_my_itf));
#endif
				break;

			case PLUS_TYPE_BIN:
#if defined(TARGET_BYZANCE_YODAG2)
				// Inkrementuju pocitadlo cekacich pokus (mazano je ve fci, ktera nastavuje flag plus_send).
				_plus_core.base_to_plus_cntr++;

				// Pokud vyprsel pocet pokuso cekani, resim to. Jinak vyskakuji ze stavove masiny a budu to zkouset znovu v pristim behu.
				// Zde NEVOLAM callback vyse, ale oblouzi si to prenos binarky sam.
				if(_plus_core.base_to_plus_cntr > PLUS_BASE_ATTEMPT_BIN){
					PROT_PLUS_CORE_BIN_ERROR("[PLUS][%s][+][BIN] Nepovedlo se odeslat data (base stale obsazeno, %d).\n\n", print_itf(*_my_itf), _plus_core.base_to_plus_cntr);
					_plus_core.config_pointer->busy = false;
					plus_bin.y.wait_for_base = false;	// Base vrstva dokoncila prenos balicku, PLUSko muze zacit s dalsim balickem.
				}
#endif
				break;
			case PLUS_TYPE_BEACON:
				_plus_core.config_pointer->busy = false;
				plus_beacon_callback_tx_failed();

				PROT_PLUS_CORE_TRACE("[PLUS][%s][+][C] >>> READY 5\n", print_itf(*_my_itf));
				break;
			case PLUS_TYPE_PING:
				_plus_core.config_pointer->busy = false;

				plus_ping_callback_tx_failed();
				PROT_PLUS_CORE_TRACE("[PLUS][%s][+][C] >>> READY 6\n", print_itf(*_my_itf));
				break;

			default:
				PROT_PLUS_CORE_ERROR("[PLUS][%s][+][C] ERROR - neplatny data typ A (%d)\n\n", print_itf(*_my_itf), _plus_core.config_pointer->type);
		}
#endif

	}
















