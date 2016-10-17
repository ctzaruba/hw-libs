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

	uint8_t send_data(uint8_t * data, uint32_t data_len, int16_t dest_short_id, DataTypes data_type);

	void send_pckt(uint8_t * data, uint16_t data_len);


#if defined(TARGET_BYZANCE_YODAG2)
	uint8_t send_bin(uint32_t bin_len, int16_t dest_short_id, DataTypes binary_type);
	void attach_ext_mem(ExtMem * extmem);
#endif

    void state_machine(void);
    bool is_ready(void);
    ProtocolBase<SerialPckt> * get_base(void);



	// Hlavni callback (pro filtrovani systemovych a uziv. callbacku)
	template<typename Tloc>
	void attach_core_callback_rx_finished(Tloc *object, void (Tloc::*member)(DataTypes, int16_t device_short_id)) {
		_protocol->attach_core_callback_rx_finished(object, member);
	}
	template<typename Tloc>
	void attach_core_callback_tx_finished(Tloc *object, void (Tloc::*member)(DataTypes)) {
		_protocol->attach_core_callback_tx_finished(object, member);
	}
	template<typename Tloc>
	void attach_core_callback_tx_long_data(Tloc *object, void (Tloc::*member)(DataTypes, int32_t)) {
		_protocol->attach_core_callback_tx_long_data(object, member);
	}
	template<typename Tloc>
	void attach_core_callback_tx_long_part(Tloc *object, void (Tloc::*member)(DataTypes)) {
		_protocol->attach_core_callback_tx_long_part(object, member);
	}
	template<typename Tloc>
	void attach_core_callback_overflow(Tloc *object, void (Tloc::*member)(void)) {
		_protocol->attach_core_callback_overflow(object, member);
	}
	template<typename Tloc>
	void attach_core_callback_tx_failed(Tloc *object, void (Tloc::*member)(DataTypes, bool, int16_t)) {
		_protocol->attach_core_callback_tx_failed(object, member);
	}
};

#endif /* SERIALPROTOCOL_H */

#endif
