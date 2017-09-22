#if BYZANCE_SUPPORTS_PROTOCOL

/*
 * File:   SerialProtocol.h

 * Author: Viktor
 *
 * Created on 24. června 2016, 11:40
 */

#if defined(TARGET_BYZANCE_BUSKITG2) || \
    defined (TARGET_BYZANCE_YODAG3E) || \
    defined(TARGET_BYZANCE_YODAG2)


#ifndef SERIALPROTOCOL_H
#define SERIALPROTOCOL_H

#include "ProtocolDefinitions.h"
#include "ProtocolTimeout.h"
#include "SerialPckt.h"
#include "ProtocolPlus.h"
#include "ExtMem.h"
#include "extmem_config.h"
#include "byzance_debug.h"






#ifndef SERIAL_PROT_DEBUGGING
#define SERIAL_PROT_DEBUGGING_LEVEL				DEBUG_LEVEL_NONE
#endif

#if SERIAL_PROT_DEBUGGING
	#if SERIAL_PROT_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define SERIAL_PROT_LOG(...);			ByzanceLogger::log(__VA_ARGS__);
	#else
		#define SERIAL_PROT_LOG(...);			{}
	#endif

	#if SERIAL_PROT_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define SERIAL_PROT_ERROR(...);			ByzanceLogger::error(__VA_ARGS__);
	#else
		#define SERIAL_PROT_ERROR(...);			{}
	#endif

	#if SERIAL_PROT_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define SERIAL_PROT_WARNING(...);		ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define SERIAL_PROT_WARNING(...);		{}
	#endif

	#if SERIAL_PROT_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define SERIAL_PROT_INFO(...);			ByzanceLogger::info(__VA_ARGS__);
	#else
		#define SERIAL_PROT_INFO(...);			{}
	#endif

	#if SERIAL_PROT_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define SERIAL_PROT_DEBUG(...);			ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define SERIAL_PROT_DEBUG(...);			{}
	#endif

	#if SERIAL_PROT_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define SERIAL_PROT_TRACE(...);			ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define SERIAL_PROT_TRACE(...);			{}
	#endif

#else
	#define SERIAL_PROT_LOG(...);				{}
	#define SERIAL_PROT_ERROR(...);				{}
	#define SERIAL_PROT_WARNING(...);			{}
	#define SERIAL_PROT_INFO(...);				{}
	#define SERIAL_PROT_DEBUG(...);				{}
	#define SERIAL_PROT_TRACE(...);				{}
#endif



class ExtMem;

class SerialProtocol{
protected:
	ProtocolTimeout 				*_tout;
	SerialPckt 						*_spckt;



public:
	ProtocolBase<SerialPckt> 			*_protocol;


	SerialProtocol(PinName tx, PinName rx, uint32_t uiBaudrate, PinName dir, DeviceStateStructTypeDef * my_id);
	int16_t send_data(uint8_t * data, uint16_t data_len, int16_t dest_short_id, bool multiple, bool need_ack, int16_t tx_id);


#if defined(TARGET_BYZANCE_YODAG2)
	void attach_ext_mem(ExtMem * extmem);
#endif

    void state_machine(void);
    bool is_ready_XXX(void);
    ProtocolBase<SerialPckt> * get_base(void);



	//Callbacky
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


};

#endif /* SERIALPROTOCOL_H */

#endif /* TARGETS DEFINED */

#endif /* BYZANCE_SUPPORTS_PROTOCOL */
