/*
 * ProtocolPlusUser.h
 *
 *  Created on: 21. 3. 2017
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLPLUSUSER_H_
#define BYZANCE_PROTOCOLPLUSUSER_H_


//#include "ProtocolPlusCore.h"
#include "ProtocolPlusCommon.h"
#include "byzance_debug.h"


#ifndef PROT_PLUS_USER_DEBUGGING
#define PROT_PLUS_USER_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if PROT_PLUS_USER_DEBUGGING
	#if PROT_PLUS_USER_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define PROT_PLUS_USER_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define PROT_PLUS_USER_LOG(...);		{}
	#endif

	#if PROT_PLUS_USER_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define PROT_PLUS_USER_ERROR(...);	ByzanceLogger::error(__VA_ARGS__);
	#else
		#define PROT_PLUS_USER_ERROR(...);	{}
	#endif

	#if PROT_PLUS_USER_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define PROT_PLUS_USER_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define PROT_PLUS_USER_WARNING(...);	{}
	#endif

	#if PROT_PLUS_USER_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define PROT_PLUS_USER_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define PROT_PLUS_USER_INFO(...);		{}
	#endif

	#if PROT_PLUS_USER_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define PROT_PLUS_USER_DEBUG(...);	ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define PROT_PLUS_USER_DEBUG(...);	{}
	#endif

	#if PROT_PLUS_USER_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define PROT_PLUS_USER_TRACE(...);	ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define PROT_PLUS_USER_TRACE(...);	{}
	#endif

#else
	#define PROT_PLUS_USER_LOG(...);			{}
	#define PROT_PLUS_USER_ERROR(...);		{}
	#define PROT_PLUS_USER_WARNING(...);		{}
	#define PROT_PLUS_USER_INFO(...);			{}
	#define PROT_PLUS_USER_DEBUG(...);		{}
	#define PROT_PLUS_USER_TRACE(...);		{}
#endif





#define PLUS_SEND_FAILED_USER				((uint32_t)5)		// Kolikrat se zopakuje pokus o odeslani user dat Base vrstvou



// #########################################################################
// ###
// ### PRENOS USER
// ###
// #########################################################################
// Hlavni union pro user data
typedef union UserTransactionStruct{
	struct{
		PlusHeadStructTypeDef			head;	// Musi byt prvni kvuli CRC na 1. bytu
		uint8_t 						data[BASE_TRANSACTION_MAX_DATA_LEN - sizeof(PlusHeadStructTypeDef)];
	} item;
    uint8_t  							all[BASE_TRANSACTION_MAX_DATA_LEN];
} UserTransactionStructTypeDef;


class ProtocolBase;
class ProtocolPlusCore;





class ProtocolPlusUser {
public:
	ProtocolPlusUser(ProtocolBase * base, ProtocolPlusCore * core);
	int16_t send_user(uint8_t * data, uint32_t data_len, int16_t usShortID);

	void plus_user_callback_rx_finished(PureRxDataStructTypeDef * rx_data);
	void plus_user_callback_tx_finished(const PureTxDataStructTypeDef * tx_data);
	void plus_user_callback_tx_failed(const PureTxDataStructTypeDef * tx_data);




	// Callbacky, ktera vyvolava Plus vrstva, aby informovala Sender.
	/*template<typename Tloc>
	void attach_plus_user_callback_rx_finished(Tloc *object, void (Tloc::*member)(PureRxDataStructTypeDef *)) {
		_plus_user_callback_rx_finished.attach(object, member);
	}
	template<typename Tloc>
	void attach_plus_user_callback_tx_finished(Tloc *object, void (Tloc::*member)(const PureTxDataStructTypeDef *)) {
		_plus_user_callback_tx_finished.attach(object, member);
	}
	template<typename Tloc>
	void attach_plus_user_callback_overflow(Tloc *object, void (Tloc::*member)(void)) {
		_plus_user_callback_overflow.attach(object, member);
	}
	template<typename Tloc>
	void attach_plus_user_callback_tx_failed(Tloc *object, void (Tloc::*member)(const PureTxDataStructTypeDef *)) {
		_plus_user_callback_tx_failed.attach(object, member);
	}*/



	template<typename Tloc>
	void attach_plus_user_callback_rx_finished(Tloc *object, void (Tloc::*member)(const uint8_t *, const  uint16_t, const int16_t)) {
		_plus_user_callback_rx_finished.attach(object, member);
	}
	template<typename Tloc>
	void attach_plus_user_callback_tx_finished(Tloc *object, void (Tloc::*member)(const uint8_t *, const  uint16_t, const int16_t)) {
		_plus_user_callback_tx_finished.attach(object, member);
	}
	template<typename Tloc>
	void attach_plus_user_callback_tx_failed(Tloc *object, void (Tloc::*member)(const uint8_t *, const  uint16_t, const int16_t)) {
		_plus_user_callback_tx_failed.attach(object, member);
	}






protected:
	ProtocolBase 											* _base = NULL;;
	ProtocolPlusCore 										* _core = NULL;;
	ItfEnum_TypeDef											* _my_itf = NULL;;

//	uint8_t													_tx_failed_cntr;


    Callback<void(const uint8_t *, const  uint16_t, const int16_t)> 			_plus_user_callback_rx_finished;
    Callback<void(const uint8_t *, const  uint16_t, const int16_t)>				_plus_user_callback_tx_finished;
    Callback<void(uint8_t)> 													_plus_user_callback_overflow;
    Callback<void(const uint8_t *, const  uint16_t, const int16_t)> 			_plus_user_callback_tx_failed;


};

#endif /* BYZANCE_PROTOCOLPLUSUSER_H_ */
