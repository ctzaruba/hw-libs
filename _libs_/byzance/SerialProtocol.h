/*
 * File:   SerialProtocol.h

 * Author: Viktor
 *
 * Created on 24. června 2016, 11:40
 */

#if defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_YODAG2)


#ifndef SERIALPROTOCOL_H
#define SERIALPROTOCOL_H

#include "ProtocolDefinitions.h"
#include "ProtocolTimeout.h"
#include "SerialPckt.h"
#include "ProtocolBase.h"
#include "ExtMem.h"
#include "extmem_config.h"


class ExtMem;



class SerialProtocol{
protected:
	ProtocolTimeout 				*_tout;
	SerialPckt 						*_spckt;



public:
	ProtocolBase<SerialPckt> 			*_protocol;


	SerialProtocol(PinName tx, PinName rx, uint32_t uiBaudrate, PinName dir, int16_t * psMyShortID);

	int16_t send_data(uint8_t * data, uint16_t data_len, int16_t dest_short_id, bool multiple = false, bool need_ack = true);

	void send_pckt(uint8_t * data, uint16_t data_len);


#if defined(TARGET_BYZANCE_YODAG2)
	uint8_t send_bin(uint32_t bin_len, int16_t dest_short_id, DataTypes binary_type);
	void attach_ext_mem(ExtMem * extmem);
#endif

    void state_machine(void);
    bool is_ready(void);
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

#endif
