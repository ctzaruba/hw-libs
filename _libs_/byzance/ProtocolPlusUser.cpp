/*
 * ProtocolPlusUser.cpp
 *
 *  Created on: 21. 3. 2017
 *      Author: Viktor
 */


#include "ProtocolPlusCore.h"
#include "ProtocolPlusUser.h"
#include "byzance_debug.h"



ProtocolPlusUser::ProtocolPlusUser(ProtocolBase * base, ProtocolPlusCore * core){
	_base = base;
	_core = core;
	_my_itf = _base->get_my_itf();
}


/**
 * Funkce pro odesilani dat ze Senderu. Typicky jde o Msg (MQTT zpravu) jdouci na Device/Yodu.
 * Tato funkce by mela byt viditelna z vnejsku.
 */
int16_t ProtocolPlusUser::send_user(const uint8_t * data, const uint32_t data_len, const int16_t dest_short_id){
	PROT_PLUS_USER_TRACE("[PLUS][%s][U] Send user\n", print_itf(*_my_itf));


	// Beru pouze validni delku dat - fixme prozatim podporuji jednotransakcni prenosy na user vrstve
	if(data_len > BASE_TRANSACTION_MAX_DATA_LEN){
		PROT_PLUS_USER_ERROR("[PLUS][%s][U] semd_user: max data length exceed (%d, max=%d)\n", print_itf(*_my_itf), data_len, BASE_TRANSACTION_MAX_DATA_LEN);
		return -101;
	}

	//Pokud data struktura obsazena, zadna data neprevezmu.
	if(_core->plus_core_queue_busy(PLUS_TYPE_USER)){
		return -102;
	}

	// Nakopiruju si CISTA odesilana data k sobe.
	memcpy(_core->_plus_core.transaction_user.item.data, data, data_len);

	// Vyplnim HLAVICKU PLUS vrstvy.
	_core->_plus_core.transaction_user.item.head.item.bType = PLUS_TYPE_USER;
	_core->_plus_core.transaction_user.item.head.item.bLen = data_len + sizeof(PlusHeadStructTypeDef);
	_core->_plus_core.transaction_user.item.head.item.bCRC = 0;	// todo doplnit crc

	// Predam pointer na CISTA + PLUS HLAVICKU ke zpracovani.
	return _core->plus_core_scheduler_add(_core->_plus_core.transaction_user.all, data_len + sizeof(PlusHeadStructTypeDef), PLUS_TYPE_USER, dest_short_id, 3, true, true);
}



void ProtocolPlusUser::plus_user_handler_rx_finished(PureRxDataStructTypeDef * rx_data){
	PROT_PLUS_USER_INFO("[PLUS][%s][U] Rx finished\n", print_itf(*_my_itf));;

	UserTransactionStructTypeDef * user = (UserTransactionStructTypeDef *) rx_data->data;

	PROT_PLUS_USER_TRACE("[PLUS][%s][U] item.head.item.bLen=%d\n", print_itf(*_my_itf), user->item.head.item.bLen);
	PROT_PLUS_USER_TRACE("[PLUS][%s][U] item.head.item.bCRC=%d\n", print_itf(*_my_itf), user->item.head.item.bCRC);
	PROT_PLUS_USER_TRACE("[PLUS][%s][U] item.head.item.bType=%d\n", print_itf(*_my_itf), user->item.head.item.bType);

	PROT_PLUS_USER_TRACE("[PLUS][%s][U] item.data_len=%d\n", print_itf(*_my_itf), user->item.head.item.bLen - sizeof(PlusHeadStructTypeDef));
	PROT_PLUS_USER_TRACE("[PLUS][%s][U] item.data=%s\n", print_itf(*_my_itf), user->item.data);

	PROT_PLUS_USER_DEBUG("[PLUS][%s][U] HEAD: bLen=%d, bCRC=%d, bType=%d, DATA: len=%d\n", print_itf(*_my_itf),user->item.head.item.bLen, user->item.head.item.bCRC, user->item.head.item.bType, user->item.head.item.bLen - sizeof(PlusHeadStructTypeDef));

	if(_plus_user_callback_rx_finished){
		_plus_user_callback_rx_finished.call(user->item.data, (uint16_t) (user->item.head.item.bLen - sizeof(PlusHeadStructTypeDef)), rx_data->src_short_id);	// Zavolam callback nahoru.
	}
}



void ProtocolPlusUser::plus_user_handler_tx_finished(const PureTxDataStructTypeDef * tx_data){
	PROT_PLUS_USER_INFO("[PLUS][%s][U] Tx finished\n", print_itf(*_my_itf));;

	UserTransactionStructTypeDef * user = (UserTransactionStructTypeDef *) tx_data->data;

	PROT_PLUS_USER_TRACE("[PLUS][%s][U] item.head.item.bLen=%d\n", print_itf(*_my_itf), user->item.head.item.bLen);
	PROT_PLUS_USER_TRACE("[PLUS][%s][U] item.head.item.bCRC=%d\n", print_itf(*_my_itf), user->item.head.item.bCRC);
	PROT_PLUS_USER_TRACE("[PLUS][%s][U] item.head.item.bType=%d\n", print_itf(*_my_itf), user->item.head.item.bType);

	PROT_PLUS_USER_TRACE("[PLUS][%s][U] item.data_len=%d\n", print_itf(*_my_itf), user->item.head.item.bLen - sizeof(PlusHeadStructTypeDef));
	PROT_PLUS_USER_TRACE("[PLUS][%s][U] item.data=%s\n", print_itf(*_my_itf), user->item.data);

	PROT_PLUS_USER_DEBUG("[PLUS][%s][U] HEAD: bLen=%d, bCRC=%d, bType=%d, DATA: len=%d\n", print_itf(*_my_itf),user->item.head.item.bLen, user->item.head.item.bCRC, user->item.head.item.bType, user->item.head.item.bLen - sizeof(PlusHeadStructTypeDef));

	if(_plus_user_callback_tx_finished){
		_plus_user_callback_tx_finished.call(user->item.data, (uint16_t) (user->item.head.item.bLen - sizeof(PlusHeadStructTypeDef)), tx_data->dest_short_id);	// Zavolam callback nahoru.
	}
}



void ProtocolPlusUser::plus_user_handler_tx_failed(const PureTxDataStructTypeDef * tx_data){
	PROT_PLUS_USER_ERROR("[PLUS][%s][U] Tx failed - user\n", print_itf(*_my_itf));

	UserTransactionStructTypeDef * user = (UserTransactionStructTypeDef *) tx_data->data;

	PROT_PLUS_USER_DEBUG("[PLUS][%s][U] item.head.item.bLen=%d\n", print_itf(*_my_itf), user->item.head.item.bLen);
	PROT_PLUS_USER_DEBUG("[PLUS][%s][U] item.head.item.bCRC=%d\n", print_itf(*_my_itf), user->item.head.item.bCRC);
	PROT_PLUS_USER_DEBUG("[PLUS][%s][U] item.head.item.bType=%d\n", print_itf(*_my_itf), user->item.head.item.bType);

	PROT_PLUS_USER_DEBUG("[PLUS][%s][U] item.data_len=%d\n", print_itf(*_my_itf), user->item.head.item.bLen - sizeof(PlusHeadStructTypeDef));
	PROT_PLUS_USER_DEBUG("[PLUS][%s][U] item.data=%s\n", print_itf(*_my_itf), user->item.data);

	PROT_PLUS_USER_ERROR("[PLUS][%s][U] HEAD: bLen=%d, bCRC=%d, bType=%d, DATA: len=%d\n", print_itf(*_my_itf),user->item.head.item.bLen, user->item.head.item.bCRC, user->item.head.item.bType, user->item.head.item.bLen - sizeof(PlusHeadStructTypeDef));

}


