/*
 * ProtocolPlusBeacon.h
 *
 *  Created on: 8. 3. 2017
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLPLUSBEACON_H_
#define BYZANCE_PROTOCOLPLUSBEACON_H_


#include "ByzanceCore.h"
#include "byzance_debug.h"
#include "ProtocolPlusCore.h"
#include "ProtocolPlusCommon.h"
#include "support_functions.h"
#include "ProtocolDefinitions.h"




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





template <class W> class ProtocolPlusBeacon{

protected:
	ItfEnum_TypeDef									* _my_itf = NULL;
	Timer											* _timer = NULL;
	Watchdog                           			 	* _wd = NULL;
    ServiceTransactionStructTypeDef					_transaction_beacon;
    ProtocolPlusCore<W>								* _core;


#if defined(TARGET_BYZANCE_YODAG2)
	Callback<void(void)> 							_sender_callback_beacon_tx_finished;	// Callback po tom, co se dokoncilo poslani beaconu.
	Callback<void(void)> 							_sender_callback_beacon_tx_failed;
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2)
	Callback<void(uint32_t, uint8_t)> 				_sender_callback_beacon_rx_finished;	// Callback po tom, co se dokoncilo prijem beaconu.
#endif
#if defined(TARGET_BYZANCE_BUSKITG2)

#endif




public:
	ProtocolPlusBeacon(void){	//W *bus, ItfEnum_TypeDef my_itf, Timer * timer, Watchdog * wd){
		/*if(my_itf == NULL){
			PROT_PLUS_BEACON_ERROR("[PLUS][%s][BEACON] Constructor: Itf NULL.\n", print_itf(*_my_itf));
		}
		_my_itf = my_itf;

		if(timer == NULL){
			PROT_PLUS_BEACON_ERROR("[PLUS][%s][BEACON] Constructor: Timer NULL.\n", print_itf(*_my_itf));
		}
		_timer = timer;

		if(wd == NULL){
			PROT_PLUS_BEACON_ERROR("[PLUS][%s][BEACON] Constructor: Wd NULL.\n", print_itf(*_my_itf));
		}
		_wd = wd;*/
	}


	void plus_beacon_attach_itf(ItfEnum_TypeDef * my_itf){
		if(my_itf == NULL){
			PROT_PLUS_BEACON_ERROR("[PLUS][%s][BEACON] Constructor: Itf NULL.\n", print_itf(*_my_itf));
		}
		_my_itf = my_itf;
	}

	void plus_beacon_attach_timer(Timer * timer){
		if(timer == NULL){
			PROT_PLUS_BEACON_ERROR("[PLUS][%s][BEACON] Constructor: Timer NULL.\n", print_itf(*_my_itf));
		}
		_timer = timer;
	}

	void plus_beacon_attach_wd(Watchdog * wd){
		if(wd == NULL){
			PROT_PLUS_BEACON_ERROR("[PLUS][%s][BEACON] Constructor: Wd NULL.\n", print_itf(*_my_itf));
		}
		_wd = wd;
	}

	void plus_beacon_attach_core(ProtocolPlusCore<W> * core){
		if(core == NULL){
			PROT_PLUS_BEACON_ERROR("[PLUS][%s][BEACON] Constructor: Core NULL.\n", print_itf(*_my_itf));
		}
		_core = core;
	}




#if defined(TARGET_BYZANCE_YODAG2)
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




#if defined(TARGET_BYZANCE_YODAG2)
	int16_t send_beacon(const uint32_t payload_address, const uint8_t index){
		PROT_PLUS_BEACON_TRACE("[PLUS][%s][BEACON] Send beacon\n", print_itf(*_my_itf));


		// Je plus vrstva obsazena?
		/*if(plus_all.state != PLUS_STATE_READY){		// fixme presunout jinam
			return -50;	// Obsazeno..
		}
		plus_all.state = PLUS_STATE_BUSY_TX;
		PROT_PLUS_TRACE("[PLUS][%s] >>> TX 19\n", print_itf(*_my_itf));*/

		//Pokud dana struktura obsazena, zadna data neprevezmu.
		if(_core->plus_queue_busy(PLUS_TYPE_BEACON)){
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
		return _core->plus_scheduler_add(_transaction_beacon.all, sizeof(ServiceTransactionStructTypeDef), PLUS_TYPE_BEACON, SHORT_ID_BROADCAST, false, false);
	}
#endif



	void plus_beacon_callback_tx_finished(void){
		PROT_PLUS_BEACON_TRACE("[PLUS][%s][BEACON] Tx Finished %s\n", print_itf(*_my_itf));
#if defined(TARGET_BYZANCE_YODAG2)
		if(_sender_callback_beacon_tx_finished){
			_sender_callback_beacon_tx_finished.call();
		}
#endif
		_core->plus_all.state = PLUS_STATE_READY;
		PROT_PLUS_BEACON_TRACE("[PLUS][%s] >>> READY 13\n", print_itf(*_my_itf));
	}



	void plus_beacon_callback_rx_finished(ServiceTransactionStructTypeDef * var){
		BYZANCE_UNUSED_ARG(var);
		PROT_PLUS_BEACON_TRACE("[PLUS][%s][BEACON] Rx Finished\n", print_itf(*_my_itf));
#if defined(TARGET_BYZANCE_WRLSKITG2)
		PROT_PLUS_BEACON_TRACE("[PLUS][%s][BEACON] Pred volanim caalbacku\n", print_itf(*_my_itf));

		if(_sender_callback_beacon_rx_finished){
			_sender_callback_beacon_rx_finished.call(var->item.address, var->item.index);
		}
#endif
		_core->plus_all.state = PLUS_STATE_READY;
		PROT_PLUS_BEACON_TRACE("[PLUS][%s] >>> READY 14\n", print_itf(*_my_itf));
	}




	void plus_beacon_callback_tx_failed(void){
		PROT_PLUS_BEACON_TRACE("[PLUS][%s][BEACON] Tx failed\n", print_itf(*_my_itf));
#if defined(TARGET_BYZANCE_YODAG2)
		if(_sender_callback_beacon_tx_failed){
			_sender_callback_beacon_tx_failed.call();
		}
#endif
		_core->plus_all.state = PLUS_STATE_READY;
		PROT_PLUS_BEACON_TRACE("[PLUS][%s] >>> READY 15\n", print_itf(*_my_itf));
	}
};



#endif /* BYZANCE_PROTOCOLPLUSBEACON_H_ */
