/*
 * ProtocolPlusCore.cpp
 *
 *  Created on: 20. 3. 2017
 *      Author: Viktor
 */

#include "ProtocolPlusCore.h"
#include "ProtocolPlusCommon.h"


    ProtocolPlusCore::ProtocolPlusCore(ProtocolBase * base){
    	_base = base;
    	_my_itf = _base->get_my_itf();

    	print_itf(*_my_itf);

		_plus_core.timer.start();
		//_plus_core.state = PLUS_STATE_READY;

		_plus_core.config_pointer = NULL;
		//plus_all.base_to_plus_flag = false;

		_plus_core.config_queue[0].busy = false;
		_plus_core.config_queue[1].busy = false;
		_plus_core.config_queue[2].busy = false;
		_plus_core.config_queue[3].busy = false;
		_plus_core.config_queue[4].busy = false;

		_plus_core.config_queue[0].data = NULL;
		_plus_core.config_queue[1].data = NULL;
		_plus_core.config_queue[2].data = NULL;
		_plus_core.config_queue[3].data = NULL;
		_plus_core.config_queue[4].data = NULL;


		// Pripojim zde definovane posluchace na udalosti z BASE vrstvy.
		_base->attach_base_callback_tx_finished(this, &ProtocolPlusCore::plus_core_callback_tx_finished);
		_base->attach_base_callback_rx_finished(this, &ProtocolPlusCore::plus_core_callback_rx_finished);
		_base->attach_base_callback_overflow(this, &ProtocolPlusCore::plus_core_callback_overflow);
		_base->attach_base_callback_tx_failed(this, &ProtocolPlusCore::plus_core_callback_tx_failed);
    }



    void ProtocolPlusCore::state_machine(void){
    	_base->state_machine();
    	plus_core_state_machine();
    }






	void ProtocolPlusCore::plus_core_state_machine(void){
		int16_t pom;

		// Mam co odesilat? Az uz predane z vyssi vrstvy nebo pozadavek z PLUSka (binarka, enumerace).
		// Zaporne cislo znaci, ze neni co odesilat a mohu tuto vetev preskocit.

		// S kazdym behem masiny si vyberu ze vsech aktualnich transakci tu nejprioritnejsi
		if(plus_scheduler_run() >= 0){
			PROT_PLUS_CORE_DEBUG("\n[PLUS][%s][C] ---------------- plus_core_state_machine ----------------\n", print_itf(*_my_itf));

			// S NULL pointerem pracovat nebudu.
			if(_plus_core.config_pointer == NULL){
				return;
			}


			// Nejdrive zkontroluju hranicni hodnoty poctu selhani.
			if((_plus_core.config_pointer->send_cntr + 1) >= _plus_core.config_pointer->send_treshold){
				// Oznacim dany pozadavek za vyrizeny a koncim s odesilanim.
				_plus_core.config_pointer->busy = false;

				PROT_PLUS_CORE_DEBUG("\n[PLUS][%s][C] send_cntr=%d, send_treshold%d\n", print_itf(*_my_itf), _plus_core.config_pointer->send_cntr ,_plus_core.config_pointer->send_treshold);

				// todo dodelat
				// Spolecne volani callbacku o selhani prenosu z Plus Core vrstvy
				if(_plus_core_callback_rejected_by_base){
					_plus_core_callback_rejected_by_base.call(_plus_core.config_pointer);
				}
				/*if(_plus_core_callback_tx_failed){
					_plus_core_callback_tx_failed.call(tx_data);
				}*/
				return;
			}


			// Kdyz neni Base priprava vysilat, ani to nebudu zkouset.
			if(_base->writeable() == false){
				return;
			}

			PROT_PLUS_CORE_ERROR("[PLUS][%s][C]plus_core_state_machine: %d\n", print_itf(*_my_itf), _plus_core.config_pointer->send_treshold);


			// Base ma volno zkusim to poslat a uvidim, co se stane.
			pom = _base->send_data(
					_plus_core.config_pointer->data,
					_plus_core.config_pointer->data_len,
					_plus_core.config_pointer->short_id,
					_plus_core.config_pointer->multiple,
					_plus_core.config_pointer->need_ack,
					_plus_core.config_pointer->tid);


			// Povedlo se odeslani do BASE vrstvy? Ano, kladna TID cisla jsou v poradku.
			if(pom >= 0){
				PROT_PLUS_CORE_INFO("[PLUS][%s][C] Send to Base.. TID=%d\n", print_itf(*_my_itf), (int16_t) pom);

				PROT_PLUS_CORE_ERROR("[PLUS][%s][C]plus_core_state_machine: %d\n", print_itf(*_my_itf), _plus_core.config_pointer->send_treshold);

				return;
			}


			// Odeslani se nepovedlo, BASE vrstva odmitla data prevzit. Poresim, proc byla data odmitnuta.
			// Pokud je duvodem prekroceni max. velikost, vyradim zpravu z CORE PLUS fronty rovnou.
			if(pom == PROT_BASE_SEND_MAX_DATA_LEN){
				PROT_PLUS_CORE_ERROR("[PLUS][%s][C] send_data: max data length exceed (%d, max=%d)\n", print_itf(*_my_itf), _plus_core.config_pointer->data_len, BASE_TRANSACTION_MAX_DATA_LEN );
				_plus_core.config_pointer->busy = false;		// Oznacim dany pozadavek za vyrizeny.

			// Data byla odmitnuta z duvodu zaneprazdnenosti BASE vrstvy.
			}else {
				PROT_PLUS_CORE_WARNING("[PLUS][%s][C] Obsazeno.. ERR=%d, type=%d\n", print_itf(*_my_itf), (int16_t) pom, (int) _plus_core.config_pointer->type);

				// Pokud timeout uz vyprsel, budu zpravu predavat do procesu opakovaneho vysilani (nize).
				// Tzn. budu po dobu timeoutu zkouset CORE PLUS data nacpat do BASE vrstvy.
				if((timeout_expired(_plus_core.timer.read_ms(), _plus_core.config_pointer->timeout, 2500))){
					PROT_PLUS_CORE_WARNING("[PLUS][%s][C] Data type: %s\n", print_itf(*_my_itf), print_data_type(_plus_core.config_pointer->type));
					PROT_PLUS_CORE_TRACE("[PLUS][%s][C] TIMEOUT QUEUE time now = %d, old time = %d\n\n", print_itf(*_my_itf), _plus_core.timer.read_ms(), _plus_core.config_pointer->timeout);
					_plus_core.config_pointer->send_cntr++;								// Inkrementuju pocitadlo selhani.
					_plus_core.config_pointer->timeout = _plus_core.timer.read_ms();	// Dam posilani novy timeout.
				}
			}
			return;


#ifdef rrrrr

			// Podle typu dat se postavim k opakovanemu cekani.
			switch(_plus_core.config_pointer->type){
				case PLUS_TYPE_USER:

					PROT_PLUS_CORE_ERROR("[PLUS][%s][C] PLUS_TYPE_USER %d/%d.\n\n", print_itf(*_my_itf), _plus_core.base_to_plus_cntr, PLUS_BASE_ATTEMPT_USER);
					// Inkrementuju pocitadlo cekacich pokus (mazano je ve fci, ktera nastavuje flag plus_send).
					_plus_core.base_to_plus_cntr++;
					break;	//todo break vymazat kdyz smazu #ifdef rrrrr

//#ifdef fdgfgf
					// Pokud vyprsel pocet pokuso cekani, resim to. Jinak vyskakuji ze stavove masiny a budu to zkouset znovu v pristim behu.
					// Zaroven zavolam callback vyse, ptz se to nepovedlo.
					if(_plus_core.base_to_plus_cntr > PLUS_BASE_ATTEMPT_USER){
						PROT_PLUS_CORE_ERROR("[PLUS][%s][C] Nepovedlo se odeslat data (base stale obsazeno, %d).\n\n", print_itf(*_my_itf), _plus_core.base_to_plus_cntr);
						/*if(plus_callback_tx_failed){
							// fixme prvni parametr a jeho validnost?
							plus_callback_tx_failed.call(_plus_core.config_pointer->data, (uint16_t) _plus_core.config_pointer->data_len, _plus_core.config_pointer->short_id);
						}*/
						_plus_core.config_pointer->busy = false;
						_plus_core.state = PLUS_STATE_READY;
						PROT_PLUS_CORE_TRACE("[PLUS][%s][C] >>> READY 2\n", print_itf(*_my_itf));
					}
//#endif
					break;



				case PLUS_TYPE_ENUM:
#if defined(TARGET_BYZANCE_YODAG2)
					// Cokoliv, co se Yodovi nepovede pri enuemraci poslat, nebudu resit. Necham Device to zopakovat a bude klid.
					_plus_core.config_pointer->busy = false;
					_plus_core.state = PLUS_STATE_READY;
					PROT_PLUS_CORE_TRACE("[PLUS][%s][C] >>> READY 4 B\n", print_itf(*_my_itf));
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
					PROT_PLUS_CORE_ENUM_ERROR("[PLUS][%s][C] Obsazeno.. enumerace, kaslat na to.\n", print_itf(*_my_itf));
					// Zrusim enumeracni pokusu
					plus_enum_process_failed_operation();		// Fce enum_state_machine() se o dalsi pokus postara sama.
					_plus_core.config_pointer->busy = false;		// Uz nechci nic posilat.
					_plus_core.state = PLUS_STATE_READY;			// FIXME  ma to tady byt? nove jsem to sem pridal 05012017
					PROT_PLUS_CORE_TRACE("[PLUS][%s][C] >>> READY 4\n", print_itf(*_my_itf));
#endif
					break;

				case PLUS_TYPE_BIN:
#if defined(TARGET_BYZANCE_YODAG2)
					// Inkrementuju pocitadlo cekacich pokus (mazano je ve fci, ktera nastavuje flag plus_send).
					_plus_core.base_to_plus_cntr++;

					// Pokud vyprsel pocet pokuso cekani, resim to. Jinak vyskakuji ze stavove masiny a budu to zkouset znovu v pristim behu.
					// Zde NEVOLAM callback vyse, ale oblouzi si to prenos binarky sam.
					if(_plus_core.base_to_plus_cntr > PLUS_BASE_ATTEMPT_BIN){
						PROT_PLUS_CORE_BIN_ERROR("[PLUS][%s][BIN] Nepovedlo se odeslat data (base stale obsazeno, %d).\n\n", print_itf(*_my_itf), _plus_core.base_to_plus_cntr);
						_plus_core.config_pointer->busy = false;
						plus_bin.y.wait_for_base = false;	// Base vrstva dokoncila prenos balicku, PLUSko muze zacit s dalsim balickem.
					}
#endif
					break;
				case PLUS_TYPE_BEACON:
					_plus_core.config_pointer->busy = false;
					plus_beacon_callback_tx_failed();

					PROT_PLUS_CORE_TRACE("[PLUS][%s][C] >>> READY 5\n", print_itf(*_my_itf));
					break;
				case PLUS_TYPE_PING:
					_plus_core.config_pointer->busy = false;

					plus_ping_callback_tx_failed();
					PROT_PLUS_CORE_TRACE("[PLUS][%s][C] >>> READY 6\n", print_itf(*_my_itf));
					break;

				default:
					PROT_PLUS_CORE_ERROR("[PLUS][%s][C] ERROR - neplatny data typ A (%d)\n\n", print_itf(*_my_itf), _plus_core.config_pointer->type);
			}
#endif
		}
	}


    // Fce je volana z BASE vrtvy.
	void ProtocolPlusCore::plus_core_callback_tx_finished(const PureTxDataStructTypeDef * tx_data){
		PROT_PLUS_CORE_DEBUG("[PLUS][%s][C] plus_core_callback_tx_finished:\n", print_itf(*_my_itf));
		PROT_PLUS_CORE_TRACE("[PLUS][%s][C] PureTxData: :len=%dB, dest_id=0x%03X, TID=%d\n", print_itf(*_my_itf), tx_data->data_len, tx_data->dest_short_id, tx_data->tid);

		// Oznacim dany pozadavek za vyrizeny.
		if(_plus_core.config_pointer != NULL){
			_plus_core.config_pointer->busy = false;
		}

		if(_plus_core_callback_tx_finished){
			_plus_core_callback_tx_finished.call(tx_data);
		}
	}

	// Fce je volana z BASE vrtvy.
	void ProtocolPlusCore::plus_core_callback_rx_finished(PureRxDataStructTypeDef * rx_data){
		PROT_PLUS_CORE_DEBUG("[PLUS][%s][C] plus_core_callback_rx_finished:\n", print_itf(*_my_itf));
		CommonTransactionStructTypeDef * loc = (CommonTransactionStructTypeDef *)rx_data->data;
		PROT_PLUS_CORE_TRACE("[PLUS][%s][C] TransferAll: crc=0x%02X, len=%d, type=%dB\n", print_itf(*_my_itf), loc->item.bCRC, loc->item.bLen, loc->item.bType);

		if(_plus_core_callback_rx_finished){
			_plus_core_callback_rx_finished.call(rx_data);
		}
	}

	// Fce je volana z BASE vrtvy.
	void ProtocolPlusCore::plus_core_callback_tx_failed(const PureTxDataStructTypeDef * tx_data){
		PROT_PLUS_CORE_DEBUG("[PLUS][%s][C] plus_core_callback_tx_failed:\n", print_itf(*_my_itf));
		PROT_PLUS_CORE_TRACE("[PLUS][%s][C] PureTxData: :len=%dB, dest_id=0x%03X, TID=%d\n", print_itf(*_my_itf), tx_data->data_len, tx_data->dest_short_id, tx_data->tid);
		CommonTransactionStructTypeDef * loc = (CommonTransactionStructTypeDef *)tx_data->data;
		PROT_PLUS_CORE_TRACE("[PLUS][%s][C] TransferAll: crc=0x%02X, len=%d, type=%dB\n", print_itf(*_my_itf), loc->item.bCRC, loc->item.bLen, loc->item.bType);


		// Zjistim si adresu modulu, s ktery pracuji a kde doslo k selhani odesilani.
		AllTransactionConfigStructTypeDef * temp = plus_config_select_transaction_tid(tx_data->tid);
		if(temp == NULL){
			PROT_PLUS_CORE_ERROR("[PLUS][%s][C] Tx Failed: TID=%d, DestId=0x%02X, DataLen=%d, TID not found in queue\n", print_itf(*_my_itf), tx_data->tid, tx_data->dest_short_id, tx_data->data_len);
			return;	// Prakticky by se vubec nemelo stat, ze TID nebudu umet priradit k polozce v queue. Kontrola pro jistotu.
		}

		print_config_queue();

		// Zjisteni se povedlo, inkrementuji pocitadlo chyb.
		temp->send_cntr++;

		PROT_PLUS_CORE_ERROR("[PLUS][%s][C] temp->send_cntr = %d\n", print_itf(*_my_itf), (int)temp->send_cntr);
		// Dam posilani novy timeout.
		temp->timeout = _plus_core.timer.read_ms();
	}


	// Fce je volana z BASE vrtvy.
	void ProtocolPlusCore::plus_core_callback_overflow(void){
		PROT_PLUS_CORE_ERROR("[PLUS][%s][C] plus_core_callback_overflow:\n", print_itf(*_my_itf));

		if(_plus_core_callback_overflow){
			_plus_core_callback_overflow.call();
		}
	}


    int16_t ProtocolPlusCore::plus_scheduler_run(){
		// Vyberu ze vsech nabufferovanych pozadavku ten s nejvyssi prioritou.
		_plus_core.config_pointer = plus_config_select_transaction_priority();


		// S NULL pointerem pracovat nebudu.
		if(_plus_core.config_pointer == NULL){
			return -1;
		}

		// Kdyz je to binarka, zaradim cekani a poskytnu ostatnim na sbernici prostor pro komunikaci.
		if(_plus_core.config_pointer->type == PLUS_TYPE_BIN){
			//Thread::wait(PLUS_SEND_BIN_WAIT);
			PROT_PLUS_CORE_ERROR("[PLUS][%s][C] todo PLUS_TYPE_BIN - doimplementovat wait\n", print_itf(*_my_itf));
			// todo mozno lepe by bylo merit si cas a tocit stavovou masinu a zde kontrolovat ten cas
		}

		// Print stavu celeho bufferu
		print_config_queue();


		PROT_PLUS_CORE_ERROR("[PLUS][%s][C]plus_scheduler_run: %d\n", print_itf(*_my_itf), _plus_core.config_pointer->send_treshold);


		// Debug vypis vybranneho datoveho typu
		// print_data_type((PLUS_DATA_TYPE) plus_all.config_pointer->type);

		// Mam co poslat, vynuluju si pocateni hodnoty nastavim startovni flag.
		//_plus_core.base_to_plus_cntr = 0;

		return _plus_core.config_pointer->tid;
	}




	int16_t ProtocolPlusCore::plus_scheduler_add(const uint8_t * head_plus_data, const int16_t data_len, const PLUS_DATA_TYPE type, const int16_t dest_id, const int8_t send_treshold, const bool multiple, const bool need_ack){
		// Kontrola vstupnich parametru.
		if(head_plus_data == NULL){
			PROT_PLUS_CORE_ERROR("[PLUS][%s][C] plus_scheduler_add - NULL trans_data\n", print_itf(*_my_itf));
			return -1;
		}


		PROT_PLUS_CORE_ERROR("[PLUS][%s][C] plus_scheduler_add: %d\n", print_itf(*_my_itf), send_treshold);

		PROT_PLUS_CORE_TRACE("[PLUS][%s][C] plus_scheduler_add entered (type=%d, data_len=%d, dest_id=0x%02X, multiple=%d, need_ack=%d)\n", print_itf(*_my_itf), type, data_len, dest_id, multiple, need_ack);

		// Nakopiruju data do config struktury s jednotlivymi prenosovymi typy.
		// Neuspech znamena uz naplnenou datovy config pro dany typ dat.
		int16_t tx_id = plus_queue_copy(head_plus_data, data_len, type, dest_id, send_treshold, multiple, need_ack);
		if(tx_id < 0){
			PROT_PLUS_CORE_WARNING("[PLUS][%s][C] plus_scheduler_add - plus_config_copy failed\n", print_itf(*_my_itf));
			return -2;
		}

		PROT_PLUS_CORE_TRACE("[PLUS][%s][C] plus_scheduler_add OK, TID=%d\n", print_itf(*_my_itf), tx_id);
		return tx_id;
	}



	// data_len - delka dal, co bych chtel poslat (delka MSG s JSON, velikost ping prikazu atd)
	int16_t ProtocolPlusCore::plus_queue_copy(const uint8_t * head_plus_data, const int16_t data_len, const PLUS_DATA_TYPE type, const int16_t dest_id, const int8_t send_treshold, const bool multiple, const bool need_ack){
		// Zpracovavam jen pokud dana struktura je volna.
		if(plus_queue_busy(type)){
			PROT_PLUS_CORE_DEBUG("[PLUS][%s][C] plus_queue_copy - config_queue IS busy (%d)\n", print_itf(*_my_itf), (int) type);
			return -2;
		}

		// Vyplnim si ridici informace pro prenos.
		_plus_core.config_queue[type].busy     		= true;
		_plus_core.config_queue[type].data_len 		= data_len;					// Delka prenasecnych dat + overhead Plus vrstvy
		_plus_core.config_queue[type].short_id 		= dest_id;
		_plus_core.config_queue[type].multiple 		= multiple;
		_plus_core.config_queue[type].need_ack 		= need_ack;
		_plus_core.config_queue[type].type 	   		= type;
		_plus_core.config_queue[type].timeout  		= _plus_core.timer.read_ms();
		_plus_core.config_queue[type].tid 	   		= rand() % 4096;				// Na ID transakce mam 12b.
		_plus_core.config_queue[type].send_cntr 	= 0;					// Pocitadlo selhani zacina na nule
		_plus_core.config_queue[type].send_treshold = send_treshold;

		// Ulozim veci, co se maji opravdu poslat pres sbernici.
		_plus_core.config_queue[type].data    = (uint8_t *) head_plus_data;

		// Vracim pridelene TID transakce.
		return _plus_core.config_queue[type].tid;
	}



	bool ProtocolPlusCore::plus_queue_busy(PLUS_DATA_TYPE type){
		PROT_PLUS_CORE_TRACE("[PLUS][%s][C] plus_queue_busy\n", print_itf(*_my_itf));

		// Debug vypis vstupni hodnoty.
		//print_data_type(type);

		// Zpracovavam jen validni typy dat.
		if((type != PLUS_TYPE_USER) && (type != PLUS_TYPE_BIN) && (type != PLUS_TYPE_ENUM) && (type != PLUS_TYPE_PING) && (type != PLUS_TYPE_BEACON)){
			PROT_PLUS_CORE_ERROR("[PLUS][%s][C] plus_config_copy - invalid input (%d)\n", print_itf(*_my_itf), (int) type);
			return true;
		}

		// Podivam se, jestli je dany typ uz aktualne zaplneny.
		if(_plus_core.config_queue[type].busy){
			PROT_PLUS_CORE_TRACE("[PLUS][%s][C] plus_queue_busy - type IS busy\n", print_itf(*_my_itf));
			return true;
		}

		PROT_PLUS_CORE_DEBUG("[PLUS][%s][C] plus_queue_busy - type (%d) NOT busy\n", print_itf(*_my_itf), (int) type);
		return false;
	}




	/**
	 * Vybere typ zpravy s nejvyssi prioritou. Nejvyssi prioritu ma prvni uvedeny typ prenosu.
	 */
	AllTransactionConfigStructTypeDef * ProtocolPlusCore::plus_config_select_transaction_priority(void){
		if(_plus_core.config_queue[PLUS_TYPE_PING].busy){
			return &_plus_core.config_queue[PLUS_TYPE_PING];
		} else if(_plus_core.config_queue[PLUS_TYPE_ENUM].busy){
			return &_plus_core.config_queue[PLUS_TYPE_ENUM];
		} else if(_plus_core.config_queue[PLUS_TYPE_BEACON].busy){
			return &_plus_core.config_queue[PLUS_TYPE_BEACON];
		} else if(_plus_core.config_queue[PLUS_TYPE_USER].busy){
			return &_plus_core.config_queue[PLUS_TYPE_USER];
		} else if(_plus_core.config_queue[PLUS_TYPE_BIN].busy){
			return &_plus_core.config_queue[PLUS_TYPE_BIN];
		}
		return NULL;
	}

	/**
	 * Vraci poinet na daty podle predaneho TID.
	 */
	AllTransactionConfigStructTypeDef * ProtocolPlusCore::plus_config_select_transaction_tid(int16_t tid){
		if(_plus_core.config_queue[PLUS_TYPE_PING].tid == tid){
			return &_plus_core.config_queue[PLUS_TYPE_PING];
		} else if(_plus_core.config_queue[PLUS_TYPE_ENUM].tid == tid){
			return &_plus_core.config_queue[PLUS_TYPE_ENUM];
		} else if(_plus_core.config_queue[PLUS_TYPE_BEACON].tid == tid){
			return &_plus_core.config_queue[PLUS_TYPE_BEACON];
		} else if(_plus_core.config_queue[PLUS_TYPE_USER].tid == tid){
			return &_plus_core.config_queue[PLUS_TYPE_USER];
		} else if(_plus_core.config_queue[PLUS_TYPE_BIN].tid == tid){
			return &_plus_core.config_queue[PLUS_TYPE_BIN];
		}
		return NULL;
	}





	void ProtocolPlusCore::print_config_queue(void){
		PROT_PLUS_CORE_INFO("[PLUS][%s][C] print config queue STATUS: ", print_itf(*_my_itf));
		uint8_t i = 0;

		if(_plus_core.config_queue[PLUS_TYPE_USER].busy){
			PROT_PLUS_CORE_INFO("USER=%4d, ", _plus_core.config_queue[PLUS_TYPE_USER].tid);
			i++;
		}else{
			PROT_PLUS_CORE_INFO("USER=    , ");
		}

		if(_plus_core.config_queue[PLUS_TYPE_ENUM].busy){
			PROT_PLUS_CORE_INFO("ENUM=%4d, ", _plus_core.config_queue[PLUS_TYPE_ENUM].tid);
			i++;
		}else{
			PROT_PLUS_CORE_INFO("ENUM=    , ");
		}
		if(_plus_core.config_queue[PLUS_TYPE_BIN].busy){
			PROT_PLUS_CORE_INFO("BIN=%4d, ", _plus_core.config_queue[PLUS_TYPE_BIN].tid);
			i++;
		}else{
			PROT_PLUS_CORE_INFO("BIN=    , ");
		}
		if(_plus_core.config_queue[PLUS_TYPE_BEACON].busy){
			PROT_PLUS_CORE_INFO("BEACON=%4d, ", _plus_core.config_queue[PLUS_TYPE_BEACON].tid);
			i++;
		}else{
			PROT_PLUS_CORE_INFO("BEACON=    , ");
		}
		if(_plus_core.config_queue[PLUS_TYPE_PING].busy){
			PROT_PLUS_CORE_INFO("PING=%4d\n", _plus_core.config_queue[PLUS_TYPE_PING].tid);
			i++;
		}else{
			PROT_PLUS_CORE_INFO("PING=    \n");
		}

		if(i > 1){
			PROT_PLUS_CORE_INFO("\n[PLUS][%s][C] OBASAZENO VICE CASTI QUEUE\n\n\n", print_itf(*_my_itf));
		}
	}












