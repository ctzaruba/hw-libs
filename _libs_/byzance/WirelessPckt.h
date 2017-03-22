/*
 * File:   WirelessPckt.h
 * Author: Viktor
 *
 * Created on 28. června 2016, 15:42
 */

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_YODAG2)

#ifndef WIRELESSS_PCKT_H
#define WIRELESSS_PCKT_H

#include "ProtocolTimeout.h"
#include "nrf905_mbed.h"
#include "ProtocolPckt.h"
#include "ProtocolBase.h"
#include "ProtocolBasePckt.h"
#include "byzance_debug.h"
#include "nrf905_mbed.h"

#include "ProtocolDriverBase.h"


#ifndef WRLS_PCKT_DEBUGGING
#define WRLS_PCKT_DEBUGGING_LEVEL			DEBUG_LEVEL_NONE
#endif

#if WRLS_PCKT_DEBUGGING
	#if WRLS_PCKT_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define WRLS_PCKT_LOG(...);			ByzanceLogger::log(__VA_ARGS__);
	#else
		#define WRLS_PCKT_LOG(...);			{}
	#endif

	#if WRLS_PCKT_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define WRLS_PCKT_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define WRLS_PCKT_ERROR(...);		{}
	#endif

	#if WRLS_PCKT_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define WRLS_PCKT_WARNING(...);		ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define WRLS_PCKT_WARNING(...);		{}
	#endif

	#if WRLS_PCKT_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define WRLS_PCKT_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define WRLS_PCKT_INFO(...);		{}
	#endif

	#if WRLS_PCKT_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define WRLS_PCKT_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define WRLS_PCKT_DEBUG(...);		{}
	#endif

	#if WRLS_PCKT_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define WRLS_PCKT_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define WRLS_PCKT_TRACE(...);		{}
	#endif

#else
	#define WRLS_PCKT_LOG(...);				{}
	#define WRLS_PCKT_ERROR(...);			{}
	#define WRLS_PCKT_WARNING(...);			{}
	#define WRLS_PCKT_INFO(...);			{}
	#define WRLS_PCKT_DEBUG(...);			{}
	#define WRLS_PCKT_TRACE(...);			{}
#endif

// determined using https://wiki.byzance.cz/wiki/lib/exe/fetch.php?media=yoda:nrf_timing.png
#define WRITEABLE_TIMEOUT_WIRELESS		6

class WirelessPckt: public ProtocolDriverBase {

public:
	NRF905 						*_nrf905;
	WirelessPckt(ByzanceSpi * byz_spi, PinName csn, PinName ce, PinName pwr, PinName txe, PinName dr, PinName am, PinName cd);
	void 						attach_working_pckt_buff(ProtocolBasePcktBuff * pckt_buffer_loc);
	int							send_pckt(uint8_t * pcData, uint16_t uiLength,  WritableTypeEnumTypeDef check_writeable = WRITABLE_TYPE_DEF);
	void 						clear_working_pckt(void);
	ProtocolTimeout *			get_timeout(void);
	bool						is_ready(void);

	uint8_t 					data_ready(void);

	void 						set_nrf_tx_address(uint32_t addr);
	uint8_t						set_nrf_rx_address(uint32_t addr);
	uint32_t					get_nrf_tx_address(void);
	uint32_t 					get_nrf_rx_address(void);

	bool 						writeable(WritableTypeEnumTypeDef type);

protected:
	ProtocolBasePckt 			* _pckt_working;
	ProtocolTimeout 			* _timeout;
	ProtocolBasePcktBuff 		* _pckt_buffer;

	Timer						*_writeable_timer;

	uint32_t					_nrf_rx_address;
	uint32_t					_nrf_tx_address;
	Callback<void(void)> 		_dr_callback;

	void 						cd_callback(void);
	void 						am_callback(void);
	void 						dr_callback(void);

	void attach_dr_callback(void (*function)(void));
	template<typename T>
	void attach_dr_callback(T *object, void (T::*member)(void)) {
		_dr_callback.attach(object, member);
	}
};

#endif

#endif
