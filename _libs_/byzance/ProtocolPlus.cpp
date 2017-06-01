/*
 * ProtocolPlus.cpp
 *
 *  Created on: 20. 3. 2017
 *      Author: Viktor
 */

#include "ProtocolPlus.h"
#include "ProtocolPlusCore.h"





	ProtocolPlus::ProtocolPlus(ProtocolBase * base){
		_base = base;									// Ulozim si pointer na base vrstu.
		_my_itf = _base->get_my_itf();					// Ulozim si infomraico interface

		_mutex = new Mutex();

		_core = new ProtocolPlusCore(_base);			// Vytvorim core objekt, core primo obsluhuje base vrstvu.
		_user = new ProtocolPlusUser(_base, _core); 	// Vytvorim user vrstvu pro odesilani msgs.
		_enum = new ProtocolPlusEnum(_base, _core); 	// Vytvorim enum vrstvu pro realizaci enuemrace.
		_ping = new ProtocolPlusPing(_base, _core); 	// Vytvorim ping vrstvu.
		_beacon = new ProtocolPlusBeacon(_base, _core); // Vytvorim beacon vrstvu.
		_bin = new ProtocolPlusBin(_base, _core); 		// Vytvorim vrstvu prenosu binarky.


		// Z Plus Core vrstvy skacu do mistnich funkci, kde data rozdelim mezi moduly (user/bin/enum/..).
		_core->attach_plus_core_callback_rx_finished(this, &ProtocolPlus::plus_callback_rx_finished);
		_core->attach_plus_core_callback_tx_finished(this, &ProtocolPlus::plus_callback_tx_finished);
		_core->attach_plus_core_callback_tx_failed(this, &ProtocolPlus::plus_callback_tx_failed);
		_core->attach_plus_core_callback_overflow(this, &ProtocolPlus::plus_callback_overflow);

		// Plus User modul (MSG/MQTT zpravy) si chce povidat ven, na udalosti tohoto mudulu reaguji taky.
		_user->attach_plus_user_callback_rx_finished(this, &ProtocolPlus::plus_user_callback_rx_finished);
		_user->attach_plus_user_callback_tx_finished(this, &ProtocolPlus::plus_user_callback_tx_finished);
		_user->attach_plus_user_callback_tx_failed(this, &ProtocolPlus::plus_user_callback_tx_failed);


#if defined(TARGET_BYZANCE_YODAG2)
		// Plus Enum modul si chce povidat ven, na udalosti tohoto mudulu reaguji taky.
		_enum->attach_plus_enum_callback_new_device_found(this, &ProtocolPlus::plus_enum_callback_new_device_found);

		// Od prenosu binarek mam take callbacky
		_bin->attach_plus_bin_callback_tx_end(this, &ProtocolPlus::plus_bin_callback_tx_end);

		// Ping callbacky
		_ping->attach_sender_callback_ping_tx_finished(this, &ProtocolPlus::plus_ping_callback_tx_finished);
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
		_enum->attach_plus_enum_callback_connection_change(this, &ProtocolPlus::plus_enum_callback_connection_change);

		_bin->attach_plus_bin_callback_rx_end(this, &ProtocolPlus::plus_bin_callback_rx_end);
		_bin->attach_plus_bin_callback_rx_start(this, &ProtocolPlus::plus_bin_callback_rx_start);

		_ping->attach_sender_callback_ping_rx_finished(this, &ProtocolPlus::plus_ping_callback_rx_finished);
#endif
	};




	void ProtocolPlus::plus_user_callback_rx_finished(const uint8_t * data, const uint16_t data_len, const int16_t short_id){
		if(_public_plus_user_callback_rx_finished){
			_public_plus_user_callback_rx_finished.call(data, data_len,short_id);
		}
	}

	void ProtocolPlus::plus_user_callback_tx_finished(const uint8_t * data, const uint16_t data_len, const int16_t short_id){
		if(_public_plus_user_callback_tx_finished){
			_public_plus_user_callback_tx_finished.call(data, data_len,short_id);
		}
	}

	void ProtocolPlus::plus_user_callback_tx_failed(const uint8_t * data, const uint16_t data_len, const int16_t short_id){
		if(_public_plus_user_callback_tx_failed){
			_public_plus_user_callback_tx_failed.call(data, data_len,short_id);
		}
	}



#if defined(TARGET_BYZANCE_YODAG2)
	void ProtocolPlus::plus_enum_callback_new_device_found(const char * full_id){
		if(_public_plus_enum_callback_new_device_found){
			_public_plus_enum_callback_new_device_found.call(full_id);
		}
	}
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	void ProtocolPlus::plus_enum_callback_connection_change(const int16_t short_id){
		if(_public_plus_enum_callback_connection_change){
			_public_plus_enum_callback_connection_change.call(short_id);
		}
	}
#endif



#if defined(TARGET_BYZANCE_YODAG2)
	void ProtocolPlus::plus_ping_callback_tx_finished(void){
		if(_public_plus_ping_callback_tx_finished){
			_public_plus_ping_callback_tx_finished.call();
		}
	}
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	void ProtocolPlus::plus_ping_callback_rx_finished(const uint32_t address, const uint8_t index){
		if(_public_plus_ping_callback_rx_finished){
			_public_plus_ping_callback_rx_finished.call(address, index);
		}
	}
#endif



#if defined(TARGET_BYZANCE_YODAG2)
	void ProtocolPlus::plus_bin_callback_tx_end(const bool success, const BIN_TYPE bin_type){
		if(_public_plus_bin_callback_tx_end){
			_public_plus_bin_callback_tx_end.call(success, bin_type);
		}
	}
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	void ProtocolPlus::plus_bin_callback_rx_end(const bool success, const BIN_TYPE bin_type){
		if(_public_plus_bin_callback_rx_end){
			_public_plus_bin_callback_rx_end.call(success, bin_type);
		}
	}

	void ProtocolPlus::plus_bin_callback_rx_start(void){
		if(_public_plus_bin_callback_rx_start){
			_public_plus_bin_callback_rx_start.call();
		}
	}
#endif





	void ProtocolPlus::state_machine(void){
		_bin->state_machine();
		_enum->state_machine();
		_core->state_machine();			// Volani Plus Core vrstvy pluska (vcetne Base vrstvy)
	}



	int16_t ProtocolPlus::send_user(const uint8_t * data, const uint32_t data_len, const int16_t dest_short_id){
		return _user->send_user(data, data_len, dest_short_id);
	}

#if defined(TARGET_BYZANCE_YODAG2)
	int16_t ProtocolPlus::send_ping(const uint32_t payload_address, const uint8_t index){
		return _ping->send_ping(payload_address, index);
	}
	int16_t ProtocolPlus::send_beacon(const uint32_t payload_address, const uint8_t index){
		return _beacon->send_beacon(payload_address, index);
	}
	int16_t ProtocolPlus::send_bin(const uint32_t binary_len, const int16_t short_id,const BIN_TYPE binary_type){
		return _bin->send_bin(binary_len, short_id, binary_type);
	}

	uint8_t ProtocolPlus::force_enum(bool broadcast, bool brute, int16_t device_index){
		return _enum->plus_enum_force(broadcast, brute, device_index);
	}

	void ProtocolPlus::restart_enumeration(void){
		_enum->restart_enumeration();
	}

	uint32_t ProtocolPlus::get_update_status(void){
		return _bin->get_update_status();
	}

	int16_t ProtocolPlus::get_my_short_id(void){
		return _base->get_my_short_id();
	}

	void ProtocolPlus::attach_ext_mem(ExtMem * ext_mem){
		if(ext_mem != NULL){
			PROT_PLUS_BIN_ERROR("[PLUS][%s][+] attach_ext_mem\n", print_itf(*_my_itf));
			_ext_mem = ext_mem;
		}
	}
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	void ProtocolPlus::attach_int_mem(IntMem * int_mem){
		if(int_mem != NULL){
			PROT_PLUS_BIN_ERROR("[PLUS][%s][+] attach_int_mem\n", print_itf(*_my_itf));
			_int_mem = int_mem;
		}
	}
#endif


	StateEnum_TypeDef ProtocolPlus::get_my_state(void){
		return _core->get_my_state();
	}
	void ProtocolPlus::set_my_state(StateEnum_TypeDef state){
		_core->set_my_state(state);
	}



	uint32_t ProtocolPlus::lock(uint32_t t){
		return (uint32_t) _mutex->lock(t);
	}

	uint32_t ProtocolPlus::unlock(void){
		return (uint32_t) _mutex->unlock();
	}




	// Fce je volana z PLUS CORE vrtvy.
	void ProtocolPlus::plus_callback_tx_finished(const Transaction_TX_t * tx_data){
		PROT_PLUS_TRACE("[PLUS][%s][+] Tx finished callback:\n", print_itf(*_my_itf));
		PROT_PLUS_DEBUG("[PLUS][%s][+] PureTxData: :len=%dB, dest_id=0x%03X, TID=%d\n", print_itf(*_my_itf), tx_data->len, tx_data->dest_short_id, tx_data->tid);

		CommonTransactionStructTypeDef * loc = (CommonTransactionStructTypeDef *)tx_data->data;
		PROT_PLUS_DEBUG("[PLUS][%s][+] TransferAll: crc=0x%02X, len=%d, type=%d\n", print_itf(*_my_itf), loc->item.bCRC, loc->item.bLen, loc->item.bType);

		// Vytahnu si typ dat a podle toho pokracuju dal.
		switch(loc->item.bType){
			case PLUS_TYPE_USER:
				_user->plus_user_handler_tx_finished(tx_data);
				break;
			case PLUS_TYPE_ENUM:
				_enum->plus_enum_handler_tx_finished(tx_data);
				break;
			case PLUS_TYPE_BIN:
				_bin->plus_bin_handler_tx_finished(tx_data);
				break;
			case PLUS_TYPE_BEACON:
				_beacon->plus_beacon_handler_tx_finished(tx_data);
				break;
			case PLUS_TYPE_PING:
				_ping->plus_ping_handler_tx_finished(tx_data);
				break;
			default:
				PROT_PLUS_ERROR("[PLUS][%s][+] ERROR - neplatny data typ B (%d)\n\n", print_itf(*_my_itf), loc->item.bType);
		}
	}




	// Fce je volana z PLUS CORE vrtvy.
	void ProtocolPlus::plus_callback_rx_finished(Transaction_RX_t * rx_data){
		PROT_PLUS_TRACE("[PLUS][%s][+] Rx finished callback:\n", print_itf(*_my_itf));
		PROT_PLUS_DEBUG("[PLUS][%s][+] PureRxData: :len=%dB, src_id=0x%03X, TID=%03d, picked=%d\n", print_itf(*_my_itf), rx_data->len, rx_data->src_short_id, rx_data->tid, rx_data->picked_up);

		CommonTransactionStructTypeDef * loc = (CommonTransactionStructTypeDef *)rx_data->data;
		PROT_PLUS_DEBUG("[PLUS][%s][+] TransferAll: crc=0x%02X, len=%d, type=%d\n", print_itf(*_my_itf), loc->item.bCRC, loc->item.bLen, loc->item.bType);

		// Vytahnu si typ dat a podle toho pokracuju dal.
		switch(loc->item.bType){
			case PLUS_TYPE_USER:
				_user->plus_user_handler_rx_finished(rx_data);
				break;
			case PLUS_TYPE_ENUM:
				_enum->plus_enum_handler_rx_finished(rx_data);
				break;
			case PLUS_TYPE_BIN:
				_bin->plus_bin_handler_rx_finished(rx_data);
				break;
			case PLUS_TYPE_BEACON:
				_beacon->plus_beacon_handler_rx_finished(rx_data);
				break;
			case PLUS_TYPE_PING:
				_ping->plus_ping_handler_rx_finished(rx_data);
				break;
			default:
				PROT_PLUS_ERROR("[PLUS][%s][+] ERROR - neplatny data typ C (%d)\n", print_itf(*_my_itf), loc->item.bType);
		}

		// Data jsem si vyzvedl
		rx_data->picked_up = PICKED_UP_STATES_DATA_PICKED;

	}

	// Fce je volana z PLUS CORE vrtvy.
	void ProtocolPlus::plus_callback_tx_failed(const Transaction_TX_t * tx_data){
		PROT_PLUS_TRACE("[PLUS][%s][+] Tx failed callback\n", print_itf(*_my_itf));
		PROT_PLUS_DEBUG("[PLUS][%s][+] PureTxData: :len=%dB, dest_id=0x%03X, TID=%d\n", print_itf(*_my_itf), tx_data->len, tx_data->dest_short_id, tx_data->tid);

		CommonTransactionStructTypeDef * loc = (CommonTransactionStructTypeDef *)tx_data->data;
		PROT_PLUS_DEBUG("[PLUS][%s][+] TransferAll: crc=0x%02X, len=%d, type=%d\n", print_itf(*_my_itf), loc->item.bCRC, loc->item.bLen, loc->item.bType);

		// Vytahnu si typ dat a podle toho pokracuju dal.
		switch(loc->item.bType){
			case PLUS_TYPE_USER:
				_user->plus_user_handler_tx_failed(tx_data);
				break;
			case PLUS_TYPE_ENUM:
				_enum->plus_enum_handler_tx_failed();
				break;
			case PLUS_TYPE_BIN:
				_bin->plus_bin_handler_tx_failed();
				break;
			case PLUS_TYPE_BEACON:
				_beacon->plus_beacon_handler_tx_failed();
				break;
			case PLUS_TYPE_PING:
				_ping->plus_ping_handler_tx_failed();
				break;
			default:
				PROT_PLUS_ERROR("[PLUS][%s][+] ERROR - neplatny data typ D (%d)\n", print_itf(*_my_itf), loc->item.bType);
		}
	}


	// Fce je volana z PLUS CORE vrtvy.
	void ProtocolPlus::plus_callback_overflow(void){
		// Toto by se nemelo nikdy stat, ptz kazdy RxFinished callback data hnedka vyzvedne, zpracuje a vymaze flag.
		PROT_PLUS_ERROR("[PLUS][%s][+] Tx overflow callback: v BASE pretekl RX buffer - nestihla se vyzvednou data prenesena protokolem.\n\n", print_itf(*_my_itf));
		/*if(_sender_callback_overflow){
			_sender_callback_overflow.call(OVERFLOW_ERR_PLUS_LVL);	// Overflow pochazi z nizsi vrstvy protokolu (BASE/PLUS).
		}*/
	}


















