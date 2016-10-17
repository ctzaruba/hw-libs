/*
 * WirelessProtocol.h
 *
 *  Created on: 28. 6. 2016
 *      Author: Viktor
 */

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_YODAG2)

#ifndef WIRELESSPROTOCOL_H_
#define WIRELESSPROTOCOL_H_

#include "ProtocolDefinitions.h"
#include "ProtocolTimeout.h"
#include "WirelessPckt.h"
#include "ProtocolBase.h"
#include "ExtMem.h"
#include "extmem_config.h"


class ExtMem;


class WirelessProtocol{
protected:
	ProtocolTimeout 					*_tout;
	WirelessPckt 						*_wpckt;


public:
	ItfStructTypeDef 					*psItf;
	ProtocolBase<WirelessPckt> 			*_protocol;



	WirelessProtocol(PinName mosi, PinName miso, PinName sck, PinName csn, PinName ce, PinName pwr, PinName txe, PinName dr, PinName am, PinName cd, int16_t * psMyShortID);
	uint8_t send_data(uint8_t * data, uint32_t data_len, int16_t dest_short_id, DataTypes data_type);
	void send_pckt(uint8_t * data, uint16_t data_len);

#if defined(TARGET_BYZANCE_YODAG2)
	uint8_t send_bin(uint32_t bin_len, int16_t dest_short_id, DataTypes binary_type);
	void attach_ext_mem(ExtMem * extmem);
#endif

    void state_machine(void);
    bool is_ready(void);
    ProtocolBase<WirelessPckt> * get_base(void);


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


#endif /* WIRELESSPROTOCOL_H_ */

#endif
