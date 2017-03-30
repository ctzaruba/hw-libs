/*
 * ProtocolPlusPing.cpp
 *
 *  Created on: 30. 3. 2017
 *      Author: Viktor
 */


#include "ProtocolPlusCore.h"
#include "ProtocolPlusPing.h"
#include "byzance_debug.h"



ProtocolPlusPing::ProtocolPlusPing(ProtocolBase * base, ProtocolPlusCore * core){
	_base = base;
	_core = core;
	_my_itf = _base->get_my_itf();
}




#if defined(TARGET_BYZANCE_YODAG2)
	int16_t ProtocolPlusPing::send_ping(const uint32_t payload_address, const uint8_t index){
		PROT_PLUS_PING_TRACE("[PLUS][%s][PING] Send ping\n", print_itf(*_my_itf));

		//Pokud dana struktura obsazena, zadna data neprevezmu.
		if(_core->plus_core_queue_busy(PLUS_TYPE_PING)){
			return -52;
		}

		PROT_PLUS_PING_DEBUG("[PLUS][%s][PING] Send PING: 0x%08X, %d\n", print_itf(*_my_itf), payload_address, index);
		_transaction_ping.item.address = payload_address;
		_transaction_ping.item.index = index;		// Promenna, ktera neni realne potreba (neco jako debug, mozno obsolete)

		// Vyplnim HLAVICKU PLUS vrstvy.
		_transaction_ping.item.head.item.bType = PLUS_TYPE_PING;
		_transaction_ping.item.head.item.bLen = sizeof(ServiceTransactionStructTypeDef);
		_transaction_ping.item.head.item.bCRC = 0;	// todo doplnit crc

		// Predam pointer na CISTA + PLUS HLAVICKU ke zpracovani.
		return _core->plus_core_scheduler_add(_transaction_ping.all, sizeof(ServiceTransactionStructTypeDef), PLUS_TYPE_PING, SHORT_ID_BROADCAST, 1, false, false);
	}
#endif


	void ProtocolPlusPing::plus_ping_handler_rx_finished(PureRxDataStructTypeDef * rx_data){
		PROT_PLUS_PING_INFO("[PLUS][%s][P] Rx finished\n", print_itf(*_my_itf));

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
		ServiceTransactionStructTypeDef * ping_data = (ServiceTransactionStructTypeDef *) rx_data->data;

		PROT_PLUS_PING_INFO("[PLUS][%s][P] address=0x%08X\n", print_itf(*_my_itf), ping_data->item.address);

		if(_sender_callback_ping_rx_finished){
			_sender_callback_ping_rx_finished.call(ping_data->item.address, ping_data->item.index);
		}
#endif
	}

	void ProtocolPlusPing::plus_ping_handler_tx_finished(const PureTxDataStructTypeDef * tx_data){
		PROT_PLUS_PING_TRACE("[PLUS][%s][P] Tx finished\n", print_itf(*_my_itf));
		ServiceTransactionStructTypeDef * ping_data = (ServiceTransactionStructTypeDef *) tx_data->data;

		PROT_PLUS_PING_INFO("[PLUS][%s][P] address=0x%08X\n", print_itf(*_my_itf), ping_data->item.address);
	}


	void ProtocolPlusPing::plus_ping_handler_tx_failed(void){
		PROT_PLUS_USER_WARNING("[PING][%s][P] Tx Failed\n", print_itf(*_my_itf));;
	}







