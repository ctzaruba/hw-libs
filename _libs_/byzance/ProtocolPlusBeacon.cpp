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




void ProtocolPlusBeacon::plus_beacon_callback_tx_finished(void){
		PROT_PLUS_BEACON_TRACE("[PLUS][%s][BEACON] Tx Finished %s\n", print_itf(*_my_itf));
#if defined(TARGET_BYZANCE_YODAG2)
		if(_sender_callback_beacon_tx_finished){
			_sender_callback_beacon_tx_finished.call();
		}
#endif
	}





void ProtocolPlusBeacon::plus_beacon_callback_rx_finished(ServiceTransactionStructTypeDef * var){
	BYZANCE_UNUSED_ARG(var);
	PROT_PLUS_BEACON_TRACE("[PLUS][%s][BEACON] Rx Finished\n", print_itf(*_my_itf));
#if defined(TARGET_BYZANCE_WRLSKITG2)
	PROT_PLUS_BEACON_TRACE("[PLUS][%s][BEACON] Pred volanim caalbacku\n", print_itf(*_my_itf));

	if(_sender_callback_beacon_rx_finished){
		_sender_callback_beacon_rx_finished.call(var->item.address, var->item.index);
	}
#endif
}



void ProtocolPlusBeacon::plus_beacon_callback_tx_failed(void){
	PROT_PLUS_BEACON_TRACE("[PLUS][%s][BEACON] Tx failed\n", print_itf(*_my_itf));
#if defined(TARGET_BYZANCE_YODAG2)
	if(_sender_callback_beacon_tx_failed){
		_sender_callback_beacon_tx_failed.call();
	}
#endif
}

