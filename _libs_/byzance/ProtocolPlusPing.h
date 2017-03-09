/*
 * ProtocolPlusPing.h
 *
 *  Created on: 8. 3. 2017
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLPLUSPING_H_
#define BYZANCE_PROTOCOLPLUSPING_H_


#include "ByzanceCore.h"
#include "byzance_debug.h"
#include "ProtocolPlusCore.h"
#include "ProtocolPlusCommon.h"
#include "support_functions.h"
#include "ProtocolDefinitions.h"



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



template <class W> class ProtocolPlusPing{

protected:
	ItfEnum_TypeDef									* _my_itf = NULL;
	Timer											* _timer = NULL;
	Watchdog                           			 	* _wd = NULL;
    ServiceTransactionStructTypeDef					_transaction_ping;
    ProtocolPlusCore<W>								* _core;


#if defined(TARGET_BYZANCE_YODAG2)
	Callback<void(void)> 							_sender_callback_ping_tx_finished;		// Callback po tom, co se dokoncilo poslani pingu.
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2)
	Callback<void(uint32_t, uint8_t)> 				_sender_callback_ping_rx_finished;		// Callback po tom, co se dokoncilo prijem pingu.
#endif
#if defined(TARGET_BYZANCE_BUSKITG2)
	Callback<void(uint32_t, uint8_t)> 				_sender_callback_ping_rx_finished;		// Callback po tom, co se dokoncilo prijem pingu.
#endif




public:
	ProtocolPlusPing(void){	//W *bus, ItfEnum_TypeDef my_itf, Timer * timer, Watchdog * wd){
		/*if(my_itf == NULL){
			PROT_PLUS_PING_ERROR("[PLUS][%s][PING] Constructor: Itf NULL.\n", print_itf(*_my_itf));
		}
		_my_itf = my_itf;

		if(timer == NULL){
			PROT_PLUS_PING_ERROR("[PLUS][%s][PING] Constructor: Timer NULL.\n", print_itf(*_my_itf));
		}
		_timer = timer;

		if(wd == NULL){
			PROT_PLUS_PING_ERROR("[PLUS][%s][PING] Constructor: Wd NULL.\n", print_itf(*_my_itf));
		}
		_wd = wd;*/
	}


	void plus_ping_attach_itf(ItfEnum_TypeDef * my_itf){
		if(my_itf == NULL){
			PROT_PLUS_PING_ERROR("[PLUS][%s][PING] Constructor: Itf NULL.\n", print_itf(*_my_itf));
		}
		_my_itf = my_itf;
	}

	void plus_ping_attach_timer(Timer * timer){
		if(timer == NULL){
			PROT_PLUS_PING_ERROR("[PLUS][%s][PING] Constructor: Timer NULL.\n", print_itf(*_my_itf));
		}
		_timer = timer;
	}

	void plus_ping_attach_wd(Watchdog * wd){
		if(wd == NULL){
			PROT_PLUS_PING_ERROR("[PLUS][%s][PING] Constructor: Wd NULL.\n", print_itf(*_my_itf));
		}
		_wd = wd;
	}

	void plus_ping_attach_core(ProtocolPlusCore<W> * core){
		if(core == NULL){
			PROT_PLUS_PING_ERROR("[PLUS][%s][PING] Constructor: Core NULL.\n", print_itf(*_my_itf));
		}
		_core = core;
	}


#if defined(TARGET_BYZANCE_YODAG2)
	template<typename Tloc>
	void attach_sender_callback_ping_tx_finished(Tloc *object, void (Tloc::*member)(void)) {
		_sender_callback_ping_tx_finished.attach(object, member);
	}
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	template<typename Tloc>
	void attach_sender_callback_ping_rx_finished(Tloc *object, void (Tloc::*member)(uint32_t, uint8_t)) {
		_sender_callback_ping_rx_finished.attach(object, member);
	}
#endif




#if defined(TARGET_BYZANCE_YODAG2)
	int16_t send_ping(const uint32_t payload_address, const uint8_t index, const PLUS_DATA_TYPE type){
		PROT_PLUS_PING_TRACE("[PLUS][%s][PING] Send ping\n", print_itf(*_my_itf));

		// Je plus vrstva obsazena?
		/*if(plus_all.state != PLUS_STATE_READY){		// fixme presunout jinam
			return -50;	// Obsazeno..
		}
		plus_all.state = PLUS_STATE_BUSY_TX;
		PROT_PLUS_TRACE("[PLUS][%s] >>> TX 19\n", print_itf(*_my_itf));*/


		//Pokud dana struktura obsazena, zadna data neprevezmu.
		if(_core->plus_queue_busy(PLUS_TYPE_PING)){
			return -52;
		}

		PROT_PLUS_PING_DEBUG("[PLUS][%s][PING] Send PING: 0x%08X, %d\n", print_itf(*_my_itf), payload_address, index);
		_transaction_ping.item.address = payload_address;
		_transaction_ping.item.index = index;

		// Vyplnim HLAVICKU PLUS vrstvy.
		_transaction_ping.item.head.item.bType = PLUS_TYPE_PING;
		_transaction_ping.item.head.item.bLen = sizeof(ServiceTransactionStructTypeDef);
		_transaction_ping.item.head.item.bCRC = 0;	// todo doplnit crc

		// Predam pointer na CISTA + PLUS HLAVICKU ke zpracovani.
		return _core->plus_scheduler_add(_transaction_ping.all, sizeof(ServiceTransactionStructTypeDef), PLUS_TYPE_PING, SHORT_ID_BROADCAST, false, false);
	}
#endif


	void plus_ping_callback_tx_finished(void){
		PROT_PLUS_PING_TRACE("[PLUS][%s][PING] Tx Finished\n", print_itf(*_my_itf));
#if defined(TARGET_BYZANCE_YODAG2)
		if(_sender_callback_ping_tx_finished){
			_sender_callback_ping_tx_finished.call();
		}
#endif
		_core->plus_all.state = PLUS_STATE_READY;
		PROT_PLUS_PING_TRACE("[PLUS][%s] >>> READY 16\n", print_itf(*_my_itf));
	}


	void plus_ping_callback_rx_finished(ServiceTransactionStructTypeDef * var){
		PROT_PLUS_PING_TRACE("[PING][%s][PING] Rx Finished\n", print_itf(*_my_itf));
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
		if(_sender_callback_ping_rx_finished){
			_sender_callback_ping_rx_finished.call(var->item.address, var->item.index);
		}
#endif
		_core->plus_all.state = PLUS_STATE_READY;
		PROT_PLUS_PING_TRACE("[PLUS][%s] >>> READY 17\n", print_itf(*_my_itf));
	}


	void plus_ping_callback_tx_failed(void){
		PROT_PLUS_PING_TRACE("[PING][%s][PING] Tx Failed\n", print_itf(*_my_itf));;
		_core->plus_all.state = PLUS_STATE_READY;
		PROT_PLUS_PING_TRACE("[PLUS][%s] >>> READY 18\n", print_itf(*_my_itf));
	}



};




#endif /* BYZANCE_PROTOCOLPLUSPING_H_ */
