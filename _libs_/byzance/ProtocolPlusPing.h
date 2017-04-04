/*
 * ProtocolPlusPing.h
 *
 *  Created on: 8. 3. 2017
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLPLUSPING_H_
#define BYZANCE_PROTOCOLPLUSPING_H_


#include "ProtocolPlusCommon.h"
#include "Countdown.h"
#include "byzance_debug.h"



#ifndef PROT_PLUS_PING_DEBUGGING
#define PROT_PLUS_PING_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if PROT_PLUS_PING_DEBUGGING
	#if PROT_PLUS_PING_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define PROT_PLUS_PING_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define PROT_PLUS_PING_LOG(...);		{}
	#endif

	#if PROT_PLUS_PING_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define PROT_PLUS_PING_ERROR(...);	ByzanceLogger::error(__VA_ARGS__);
	#else
		#define PROT_PLUS_PING_ERROR(...);	{}
	#endif

	#if PROT_PLUS_PING_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define PROT_PLUS_PING_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define PROT_PLUS_PING_WARNING(...);	{}
	#endif

	#if PROT_PLUS_PING_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define PROT_PLUS_PING_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define PROT_PLUS_PING_INFO(...);		{}
	#endif

	#if PROT_PLUS_PING_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define PROT_PLUS_PING_DEBUG(...);	ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define PROT_PLUS_PING_DEBUG(...);	{}
	#endif

	#if PROT_PLUS_PING_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define PROT_PLUS_PING_TRACE(...);	ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define PROT_PLUS_PING_TRACE(...);	{}
	#endif

#else
	#define PROT_PLUS_PING_LOG(...);			{}
	#define PROT_PLUS_PING_ERROR(...);		{}
	#define PROT_PLUS_PING_WARNING(...);		{}
	#define PROT_PLUS_PING_INFO(...);			{}
	#define PROT_PLUS_PING_DEBUG(...);		{}
	#define PROT_PLUS_PING_TRACE(...);		{}
#endif


class ProtocolPlusPing{

protected:
	ProtocolBase 											* _base = NULL;
	ProtocolPlusCore 										* _core = NULL;
	ItfEnum_TypeDef											* _my_itf = NULL;

	ServiceTransactionStructTypeDef							_transaction_ping;


#if defined(TARGET_BYZANCE_YODAG2)
	Callback<void(void)> 									_sender_callback_ping_tx_finished;		// Callback po tom, co se dokoncilo poslani pingu.
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2)
	Callback<void(const uint32_t, const uint8_t)> 			_sender_callback_ping_rx_finished;		// Callback po tom, co se dokoncilo prijem pingu.
#endif
#if defined(TARGET_BYZANCE_BUSKITG2)
	Callback<void(const uint32_t, const uint8_t)> 			_sender_callback_ping_rx_finished;		// Callback po tom, co se dokoncilo prijem pingu.
#endif




public:
	ProtocolPlusPing(ProtocolBase * base, ProtocolPlusCore * core);


#if defined(TARGET_BYZANCE_YODAG2)
	int16_t send_ping(const uint32_t payload_address, const uint8_t index);

	template<typename Tloc>
	void attach_sender_callback_ping_tx_finished(Tloc *object, void (Tloc::*member)(void)) {
		_sender_callback_ping_tx_finished.attach(object, member);
	}
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	template<typename Tloc>
	void attach_sender_callback_ping_rx_finished(Tloc *object, void (Tloc::*member)(const uint32_t, const uint8_t)) {
		_sender_callback_ping_rx_finished.attach(object, member);
	}
#endif

	void plus_ping_handler_rx_finished(Transaction_RX_t * rx_data);
	void plus_ping_handler_tx_finished(const Transaction_TX_t * tx_data);
	void plus_ping_handler_tx_failed(void);
};




#endif /* BYZANCE_PROTOCOLPLUSPING_H_ */
