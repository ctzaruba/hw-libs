/*
 * ProtocolPlusBeacon.h
 *
 *  Created on: 8. 3. 2017
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLPLUSBEACON_H_
#define BYZANCE_PROTOCOLPLUSBEACON_H_


#include "ProtocolPlusCommon.h"
#include "Countdown.h"
#include "byzance_debug.h"





#ifndef PROT_PLUS_BEACON_DEBUGGING
#define PROT_PLUS_BEACON_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if PROT_PLUS_BEACON_DEBUGGING
	#if PROT_PLUS_BEACON_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define PROT_PLUS_BEACON_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define PROT_PLUS_BEACON_LOG(...);		{}
	#endif

	#if PROT_PLUS_BEACON_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define PROT_PLUS_BEACON_ERROR(...);	ByzanceLogger::error(__VA_ARGS__);
	#else
		#define PROT_PLUS_BEACON_ERROR(...);	{}
	#endif

	#if PROT_PLUS_BEACON_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define PROT_PLUS_BEACON_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define PROT_PLUS_BEACON_WARNING(...);	{}
	#endif

	#if PROT_PLUS_BEACON_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define PROT_PLUS_BEACON_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define PROT_PLUS_BEACON_INFO(...);		{}
	#endif

	#if PROT_PLUS_BEACON_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define PROT_PLUS_BEACON_DEBUG(...);	ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define PROT_PLUS_BEACON_DEBUG(...);	{}
	#endif

	#if PROT_PLUS_BEACON_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define PROT_PLUS_BEACON_TRACE(...);	ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define PROT_PLUS_BEACON_TRACE(...);	{}
	#endif

#else
	#define PROT_PLUS_BEACON_LOG(...);			{}
	#define PROT_PLUS_BEACON_ERROR(...);		{}
	#define PROT_PLUS_BEACON_WARNING(...);		{}
	#define PROT_PLUS_BEACON_INFO(...);			{}
	#define PROT_PLUS_BEACON_DEBUG(...);		{}
	#define PROT_PLUS_BEACON_TRACE(...);		{}
#endif





class ProtocolPlusBeacon{

protected:
	ProtocolBase 											* _base = NULL;
	ProtocolPlusCore 										* _core = NULL;
	ItfEnum_TypeDef											* _my_itf = NULL;

    ServiceTransactionStructTypeDef							_transaction_beacon;


#if defined(TARGET_BYZANCE_YODAG2)
	Callback<void(void)> 									_sender_callback_beacon_tx_finished;	// Callback po tom, co se dokoncilo poslani beaconu.
	Callback<void(void)> 									_sender_callback_beacon_tx_failed;
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2)
	Callback<void(uint32_t, uint8_t)> 						_sender_callback_beacon_rx_finished;	// Callback po tom, co se dokoncilo prijem beaconu.
#endif
#if defined(TARGET_BYZANCE_BUSKITG2)

#endif




public:
	ProtocolPlusBeacon(ProtocolBase * base, ProtocolPlusCore * core);


#if defined(TARGET_BYZANCE_YODAG2)
	int16_t send_beacon(const uint32_t payload_address, const uint8_t index);


	template<typename Tloc>
	void attach_sender_callback_beacon_tx_finished(Tloc *object, void (Tloc::*member)(void)) {
		_sender_callback_beacon_tx_finished.attach(object, member);
	}

	template<typename Tloc>
	void attach_sender_callback_beacon_tx_failed(Tloc *object, void (Tloc::*member)(void)) {
		_sender_callback_beacon_tx_failed.attach(object, member);
	}
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2)
	template<typename Tloc>
	void attach_sender_callback_beacon_rx_finished(Tloc *object, void (Tloc::*member)(uint32_t, uint8_t)) {
		_sender_callback_beacon_rx_finished.attach(object, member);
	}
#endif


	void plus_beacon_handler_rx_finished(PureRxDataStructTypeDef * rx_data);
	void plus_beacon_handler_tx_finished(const PureTxDataStructTypeDef * tx_data);
	void plus_beacon_handler_tx_failed(void);
};



#endif /* BYZANCE_PROTOCOLPLUSBEACON_H_ */
