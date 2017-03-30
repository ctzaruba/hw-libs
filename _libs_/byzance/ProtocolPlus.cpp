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


		// Z Plus Core vrstvy skacu do mistnich funkci, kde data rozdelim mezi moduly (user/bin/enum/..).
		_core->attach_plus_core_callback_rx_finished(this, &ProtocolPlus::plus_callback_rx_finished);
		_core->attach_plus_core_callback_tx_finished(this, &ProtocolPlus::plus_callback_tx_finished);
		_core->attach_plus_core_callback_tx_failed(this, &ProtocolPlus::plus_callback_tx_failed);
		_core->attach_plus_core_callback_overflow(this, &ProtocolPlus::plus_callback_overflow);

		// Plus User modul (MSG/MQTT zpravy) si chce povidat ven, na udalosti tohoto mudulu reaguji taky.
		_user->attach_plus_user_callback_rx_finished(this, &ProtocolPlus::plus_user_callback_rx_finished);
		_user->attach_plus_user_callback_tx_finished(this, &ProtocolPlus::plus_user_callback_tx_finished);
		_user->attach_plus_user_callback_tx_failed(this, &ProtocolPlus::plus_user_callback_tx_failed);


		// Plus Enum modul si chce povidat ven, na udalosti tohoto mudulu reaguji taky.
#if defined(TARGET_BYZANCE_YODAG2)
		_enum->attach_plus_enum_callback_new_device_found(this, &ProtocolPlus::plus_enum_callback_new_device_found);
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
		_enum->attach_plus_enum_callback_connection_change(this, &ProtocolPlus::plus_enum_callback_connection_change);
#endif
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

#if defined(TARGET_BYZANCE_YODAG2)
	void ProtocolPlus::plus_enum_callback_new_device_found(const char * full_id){
		_public_plus_enum_callback_new_device_found.call(full_id);
	}
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	void ProtocolPlus::plus_enum_callback_connection_change(const int16_t short_id){
		_public_plus_enum_callback_connection_change.call(short_id);
	}
#endif

	void ProtocolPlus::state_machine(void){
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
#endif

	uint32_t ProtocolPlus::lock(uint32_t t){
		return (uint32_t) _mutex->lock(t);
	}

	uint32_t ProtocolPlus::unlock(void){
		return (uint32_t) _mutex->unlock();
	}




	// Fce je volana z PLUS CORE vrtvy.
	void ProtocolPlus::plus_callback_tx_finished(const PureTxDataStructTypeDef * tx_data){
		PROT_PLUS_TRACE("[PLUS][%s][+] Tx finished callback:\n", print_itf(*_my_itf));
		PROT_PLUS_DEBUG("[PLUS][%s][+] PureTxData: :len=%dB, dest_id=0x%03X, TID=%d\n", print_itf(*_my_itf), tx_data->data_len, tx_data->dest_short_id, tx_data->tid);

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
				//PROT_PLUS_BIN_INFO("[PLUS][%s][+][BIN] Tx finished: len=%dB, TID=%d\n", print_itf(*_my_itf), tx_data->data_len, tx_data->tid);
				//plus_bin_callback_tx_finished(NULL);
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
	void ProtocolPlus::plus_callback_rx_finished(PureRxDataStructTypeDef * rx_data){
		PROT_PLUS_TRACE("[PLUS][%s][+] Rx finished callback:\n", print_itf(*_my_itf));
		PROT_PLUS_DEBUG("[PLUS][%s][+] PureRxData: :len=%dB, src_id=0x%03X, TID=%03d, picked=%d, time=%d\n", print_itf(*_my_itf), rx_data->data_buff_filled, rx_data->src_short_id, rx_data->tid, rx_data->picked_up, rx_data->time);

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
				//PROT_PLUS_BIN_INFO("\n");
				//PROT_PLUS_BIN_DEBUG("[PLUS][%s][+][BIN] RX finished: TID=%d\n", print_itf(*_my_itf), rx_data->tid);
				//plus_bin_callback_rx_finished((BinTransactionStructTypeDef *)loc->all);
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
	void ProtocolPlus::plus_callback_tx_failed(const PureTxDataStructTypeDef * tx_data){
		PROT_PLUS_TRACE("[PLUS][%s][+] Tx failed callback\n", print_itf(*_my_itf));
		PROT_PLUS_DEBUG("[PLUS][%s][+] PureTxData: :len=%dB, dest_id=0x%03X, TID=%d\n", print_itf(*_my_itf), tx_data->data_len, tx_data->dest_short_id, tx_data->tid);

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
				//PROT_PLUS_BIN_INFO("\n[PLUS][%s][+][BIN] Tx Failed: len=%dB, TID=%d\n", print_itf(*_my_itf), tx_data->data_len, tx_data->tid);
				//plus_bin_callback_tx_failed();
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
		PROT_PLUS_TRACE("[PLUS][%s][+] Tx overflow callback: v BASE pretekl RX buffer - nestihla se vyzvednou data prenesena protokolem.\n\n", print_itf(*_my_itf));
		/*if(_sender_callback_overflow){
			_sender_callback_overflow.call(OVERFLOW_ERR_PLUS_LVL);	// Overflow pochazi z nizsi vrstvy protokolu (BASE/PLUS).
		}*/
	}


















