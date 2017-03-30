/*
 * ProtocolPlusBeacon.cpp
 *
 *  Created on: 30. 3. 2017
 *      Author: Viktor
 */


#include "ProtocolPlusCore.h"
#include "ProtocolPlusBeacon.h"
#include "byzance_debug.h"



ProtocolPlusBeacon::ProtocolPlusBeacon(ProtocolBase * base, ProtocolPlusCore * core){
	_base = base;
	_core = core;
	_my_itf = _base->get_my_itf();
}


#if defined(TARGET_BYZANCE_YODAG2)
int16_t ProtocolPlusBeacon::send_beacon(const uint32_t payload_address, const uint8_t index){
	PROT_PLUS_BEACON_TRACE("[PLUS][%s][BEACON] Send beacon\n", print_itf(*_my_itf));

	//Pokud dana struktura obsazena, zadna data neprevezmu.
	if(_core->plus_core_queue_busy(PLUS_TYPE_BEACON)){
		return -52;
	}

	PROT_PLUS_BEACON_DEBUG("[PLUS][%s][BEACON] Send Beacon: 0x%08X, %d\n", print_itf(*_my_itf), payload_address, index);
	_transaction_beacon.item.address = payload_address;
	_transaction_beacon.item.index = index;

	// Vyplnim HLAVICKU PLUS vrstvy.
	_transaction_beacon.item.head.item.bType = PLUS_TYPE_BEACON;
	_transaction_beacon.item.head.item.bLen = sizeof(ServiceTransactionStructTypeDef);
	_transaction_beacon.item.head.item.bCRC = 0;	// todo doplnit crc

	// Predam pointer na CISTA + PLUS HLAVICKU ke zpracovani.
	return _core->plus_core_scheduler_add(_transaction_beacon.all, sizeof(ServiceTransactionStructTypeDef), PLUS_TYPE_BEACON, SHORT_ID_BROADCAST, 1, false, false);
}
#endif




void ProtocolPlusBeacon::plus_beacon_handler_rx_finished(PureRxDataStructTypeDef * rx_data){
	PROT_PLUS_BEACON_TRACE("[PLUS][%s][B] Rx finished\n", print_itf(*_my_itf));

#if defined(TARGET_BYZANCE_WRLSKITG2)
	ServiceTransactionStructTypeDef * beacon_data = (ServiceTransactionStructTypeDef *) rx_data->data;

	PROT_PLUS_BEACON_INFO("[PLUS][%s][B] address=0x%08X\n", print_itf(*_my_itf), beacon_data->item.address);
	if(_sender_callback_beacon_rx_finished){
		_sender_callback_beacon_rx_finished.call(beacon_data->item.address, beacon_data->item.index);
	}
#endif
}


void ProtocolPlusBeacon::plus_beacon_handler_tx_finished(const PureTxDataStructTypeDef * tx_data){
	PROT_PLUS_BEACON_TRACE("[PLUS][%s][B] Tx finished\n", print_itf(*_my_itf));
	ServiceTransactionStructTypeDef * beacon_data = (ServiceTransactionStructTypeDef *) tx_data->data;

	PROT_PLUS_BEACON_INFO("[PLUS][%s][B] address=0x%08X\n", print_itf(*_my_itf), beacon_data->item.address);

#if defined(TARGET_BYZANCE_YODAG2)
		if(_sender_callback_beacon_tx_finished){
			_sender_callback_beacon_tx_finished.call();
		}
#endif
	}



void ProtocolPlusBeacon::plus_beacon_handler_tx_failed(void){
	PROT_PLUS_BEACON_TRACE("[PLUS][%s][BEACON] Tx failed\n", print_itf(*_my_itf));
#if defined(TARGET_BYZANCE_YODAG2)
	if(_sender_callback_beacon_tx_failed){
		_sender_callback_beacon_tx_failed.call();
	}
#endif
}

