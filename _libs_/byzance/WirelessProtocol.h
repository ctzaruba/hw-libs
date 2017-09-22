#if BYZANCE_SUPPORTS_PROTOCOL

/*
 * WirelessProtocol.h
 *
 *  Created on: 28. 6. 2016
 *      Author: Viktor
 */

#if defined(TARGET_BYZANCE_WRLSKITG2) || \
    defined(TARGET_BYZANCE_YODAG3E) || \
    defined(TARGET_BYZANCE_YODAG2)

#ifndef WIRELESSPROTOCOL_H_
#define WIRELESSPROTOCOL_H_

#include "ProtocolDefinitions.h"
#include "ProtocolPlus.h"
#include "WirelessPckt.h"
#include "ProtocolPlus.h"
#include "ExtMem.h"
#include "extmem_config.h"
#include "byzance_debug.h"





#ifndef WRLS_PROT_DEBUGGING
#define WRLS_PROT_DEBUGGING_LEVEL			DEBUG_LEVEL_NONE
#endif

#if WRLS_PROT_DEBUGGING
	#if WRLS_PROT_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define WRLS_PROT_LOG(...);			ByzanceLogger::log(__VA_ARGS__);
	#else
		#define WRLS_PROT_LOG(...);			{}
	#endif

	#if WRLS_PROT_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define WRLS_PROT_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define WRLS_PROT_ERROR(...);		{}
	#endif

	#if WRLS_PROT_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define WRLS_PROT_WARNING(...);		ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define WRLS_PROT_WARNING(...);		{}
	#endif

	#if WRLS_PROT_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define WRLS_PROT_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define WRLS_PROT_INFO(...);		{}
	#endif

	#if WRLS_PROT_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define WRLS_PROT_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define WRLS_PROT_DEBUG(...);		{}
	#endif

	#if WRLS_PROT_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define WRLS_PROT_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define WRLS_PROT_TRACE(...);		{}
	#endif

#else
	#define WRLS_PROT_LOG(...);				{}
	#define WRLS_PROT_ERROR(...);			{}
	#define WRLS_PROT_WARNING(...);			{}
	#define WRLS_PROT_INFO(...);			{}
	#define WRLS_PROT_DEBUG(...);			{}
	#define WRLS_PROT_TRACE(...);			{}
#endif



class ExtMem;

class WirelessProtocol{
protected:
	ProtocolTimeout 					*_tout;
	WirelessPckt 						*_spckt;

#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E) || \
	defined(TARGET_BYZANCE_WRLSKITG2)
	Callback<void(void)> 				_dr_callback;
#endif


public:
	//ItfStructTypeDef 					*psItf;
	ProtocolBase<WirelessPckt> 			*_protocol;



	WirelessProtocol(ByzanceSpi * byz_spi, PinName csn, PinName ce, PinName pwr, PinName txe, PinName dr, PinName am, PinName cd, DeviceStateStructTypeDef * my_id);
	int16_t send_data(uint8_t * data, uint16_t data_len, int16_t dest_short_id, bool multiple, bool need_ack, int16_t tx_id);

#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
	void attach_ext_mem(ExtMem * extmem);
#endif

    void state_machine(void);
    bool is_ready(void);
    ProtocolBase<WirelessPckt> * get_base(void);
    WirelessPckt * get_pckt(void);
    void dr_callback(void);


	// Callbacky
	template<typename Tloc>
	void attach_base_callback_rx_finished(Tloc *object, void (Tloc::*member)(PureRxDataStructTypeDef *)) {
		_protocol->attach_base_callback_rx_finished(object, member);
	}
	template<typename Tloc>
	void attach_base_callback_tx_finished(Tloc *object, void (Tloc::*member)(const PureTxDataStructTypeDef *)) {
		_protocol->attach_base_callback_tx_finished(object, member);
	}
	template<typename Tloc>
	void attach_base_callback_overflow(Tloc *object, void (Tloc::*member)(void)) {
		_protocol->attach_base_callback_overflow(object, member);
	}
	template<typename Tloc>
	void attach_base_callback_tx_failed(Tloc *object, void (Tloc::*member)(const PureTxDataStructTypeDef *)) {
		_protocol->attach_base_callback_tx_failed(object, member);
	}

	void attach_dr_callback(void (*function)(void)) {
		_spckt->attach_dr_callback(function);
	}
	template<typename Tloc>
	void attach_dr_callback(Tloc *object, void (Tloc::*member)(void)) {
		_spckt->attach_dr_callback(object, member);
	}
};


#endif /* WIRELESSPROTOCOL_H_ */

#endif /* TARGETS DEFINED */

#endif /* BYZANCE_SUPPORTS_PROTOCOL */
