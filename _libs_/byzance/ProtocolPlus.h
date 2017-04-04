/*
 * ProtocolPlus.h
 *
 *  Created on: 6. 9. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLPLUS_H_
#define BYZANCE_PROTOCOLPLUS_H_

#include "DevList.h"
#include "ByzanceCore.h"
#include "ProtocolDefinitions.h"
#include "byzance_debug.h"
#include "devlist_structs.h"

#include "ProtocolBase.h"
#include "ProtocolPlusCore.h"
#include "ProtocolPlusUser.h"
#include "ProtocolPlusEnum.h"
#include "ProtocolPlusPing.h"
#include "ProtocolPlusBeacon.h"
#include "ProtocolPlusBin.h"

#include "IntMem.h"
#include "intmem_config.h"
#include "error_codes.h"
#include "LedModule.h"
#include "Watchdog.h"

#include "StructRoutines.h"





#ifndef PROT_PLUS_DEBUGGING
#define PROT_PLUS_DEBUGGING_LEVEL			DEBUG_LEVEL_NONE
#endif

#if PROT_PLUS_DEBUGGING
	#if PROT_PLUS_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define PROT_PLUS_LOG(...);			ByzanceLogger::log(__VA_ARGS__);
	#else
		#define PROT_PLUS_LOG(...);			{}
	#endif

	#if PROT_PLUS_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define PROT_PLUS_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define PROT_PLUS_ERROR(...);		{}
	#endif

	#if PROT_PLUS_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define PROT_PLUS_WARNING(...);		ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define PROT_PLUS_WARNING(...);		{}
	#endif

	#if PROT_PLUS_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define PROT_PLUS_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define PROT_PLUS_INFO(...);		{}
	#endif

	#if PROT_PLUS_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define PROT_PLUS_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define PROT_PLUS_DEBUG(...);		{}
	#endif

	#if PROT_PLUS_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define PROT_PLUS_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define PROT_PLUS_TRACE(...);		{}
	#endif
#else
	#define PROT_PLUS_LOG(...);				{}
	#define PROT_PLUS_ERROR(...);			{}
	#define PROT_PLUS_WARNING(...);			{}
	#define PROT_PLUS_INFO(...);			{}
	#define PROT_PLUS_DEBUG(...);			{}
	#define PROT_PLUS_TRACE(...);			{}
#endif




class ExtMem;


class ProtocolPlus {
protected:
	ProtocolBase											* _base = NULL;
	ProtocolPlusCore										* _core = NULL;
	ProtocolPlusUser										* _user = NULL;
	ProtocolPlusEnum										* _enum = NULL;
	ProtocolPlusPing										* _ping = NULL;
	ProtocolPlusBeacon										* _beacon = NULL;
	ProtocolPlusBin											* _bin = NULL;

	ItfEnum_TypeDef											* _my_itf  = NULL;
    Watchdog                                				* _wd = NULL;
    Mutex													* _mutex = NULL;


#if defined(TARGET_BYZANCE_YODAG2)
    ExtMem 													* _ext_mem = NULL;
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2)
	IntMem 													* _int_mem = NULL;
	Callback<void(uint32_t, uint8_t)> 						_sender_callback_beacon_rx_finished;	// Callback po tom, co se dokoncilo prijem beaconu.
#endif

#if defined(TARGET_BYZANCE_BUSKITG2)
	IntMem 													* _int_mem = NULL;
	Callback<void(uint32_t, uint8_t)> 						_sender_callback_ping_rx_finished;		// Callback po tom, co se dokoncilo prijem pingu.
#endif




    Callback<void(const uint8_t *, const  uint16_t, const int16_t)> 			_public_plus_user_callback_rx_finished;
    Callback<void(const uint8_t *, const  uint16_t, const int16_t)>				_public_plus_user_callback_tx_finished;
    Callback<void(const uint8_t *, const  uint16_t, const int16_t)> 			_public_plus_user_callback_tx_failed;

#if defined(TARGET_BYZANCE_YODAG2)
    Callback<void(const char *)> 												_public_plus_enum_callback_new_device_found;
    Callback<void(void)> 														_public_plus_ping_callback_tx_finished;			// Callback po tom, co se dokoncilo prijem pingu.

    Callback<void(const bool, const BIN_TYPE)> 									_public_plus_bin_callback_tx_end;			// Prenos binarky byl dokoncen.
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
    Callback<void(const int16_t)> 												_public_plus_enum_callback_connection_change;
    Callback<void(const uint32_t, const uint8_t)> 								_public_plus_ping_callback_rx_finished;			// Callback po tom, co se dokoncilo prijem pingu.

	Callback<void(const bool, const BIN_TYPE)> 									_public_plus_bin_callback_rx_end;			// Prenos binarky byl dokoncen.
	Callback<void(void)> 														_public_plus_bin_callback_rx_start;		// Prenos binarky prave zacal.
#endif





	// Callbacky, ktere vola Plus Core vrstva a v Plus se vyhodnocuji a tridi mezi moduly (user/bin/enum/..).
	void plus_callback_rx_finished(Transaction_RX_t * rx_data);
	void plus_callback_tx_finished(const Transaction_TX_t * tx_data);
	void plus_callback_tx_failed(const Transaction_TX_t * tx_data);
	void plus_callback_overflow(void);

	// Callbaky pro Plus User modul - udalosti, ktere pochazi z Plus User a maji jit ven z Plus do Senderu.
	void plus_user_callback_rx_finished(const uint8_t * data, const uint16_t data_len, const int16_t short_id);
	void plus_user_callback_tx_finished(const uint8_t * data, const uint16_t data_len, const int16_t short_id);
	void plus_user_callback_tx_failed(const uint8_t * data, const uint16_t data_len, const int16_t short_id);

	// Callbaky pro Plus Enum modul - udalosti, ktere pochazi z Plus Enum a maji jit ven z Plus do Senderu.
	void plus_enum_callback_new_device_found(const char * full_id);
	void plus_enum_callback_connection_change(const int16_t short_id);


	void plus_ping_callback_tx_finished(void);
	void plus_ping_callback_rx_finished(const uint32_t address, const uint8_t index);


	// Callbacky pro prenos binarky
	void plus_bin_callback_tx_end(const bool success, const BIN_TYPE bin_type);
	void plus_bin_callback_rx_end(const bool success, const BIN_TYPE bin_type);
	void plus_bin_callback_rx_start(void);


public:
	ProtocolPlus(ProtocolBase * base);

	void state_machine(void);

	int16_t send_user(const uint8_t * data, const uint32_t data_len, const int16_t dest_short_id);
	int16_t send_ping(const uint32_t payload_address, const uint8_t index);
	int16_t send_beacon(const uint32_t payload_address, const uint8_t index);
	int16_t send_bin(const uint32_t binary_len, const int16_t short_id,const BIN_TYPE binary_type);
	uint8_t force_enum(bool broadcast, bool brute, int16_t device_index);
	void 	restart_enumeration(void);
	uint32_t get_update_status(void);
	StateEnum_TypeDef get_my_state(void);
	void 	set_my_state(StateEnum_TypeDef state);
	int16_t get_my_short_id(void);
	void 	attach_ext_mem(ExtMem * ext_mem);
	void 	attach_int_mem(IntMem * int_mem);
	uint32_t lock(uint32_t t);
	uint32_t unlock(void);




	// Callbacky, ktera vyvolava Plus vrstva, aby informovala Sender o udalostech od plus User modulu.
	void attach_public_plus_user_callback_rx_finished(void (*function)(const uint8_t *, const  uint16_t, const int16_t)) {
		_public_plus_user_callback_rx_finished.attach(function);
	}
	template<typename Tloc>
	void attach_public_plus_user_callback_rx_finished(Tloc *object, void (Tloc::*member)(const uint8_t *, const  uint16_t, const int16_t)) {
		_public_plus_user_callback_rx_finished.attach(object, member);
	}


	void attach_public_plus_user_callback_tx_finished(void (*function)(const uint8_t *, const  uint16_t, const int16_t)) {
		_public_plus_user_callback_tx_finished.attach(function);
	}
	template<typename Tloc>
	void attach_public_plus_user_callback_tx_finished(Tloc *object, void (Tloc::*member)(const uint8_t *, const  uint16_t, const int16_t)) {
		_public_plus_user_callback_tx_finished.attach(object, member);
	}


	void attach_public_plus_user_callback_tx_failed(void (*function)(const uint8_t *, const  uint16_t, const int16_t)) {
		_public_plus_user_callback_tx_failed.attach(function);
	}
	template<typename Tloc>
	void attach_public_plus_user_callback_tx_failed(Tloc *object, void (Tloc::*member)(const uint8_t *, const  uint16_t, const int16_t)) {
		_public_plus_user_callback_tx_failed.attach(object, member);
	}

#if defined(TARGET_BYZANCE_YODAG2)
	void attach_public_plus_enum_callback_new_device_found(void (*function)(const char *)) {
		_public_plus_enum_callback_new_device_found.attach(function);
	}
	template<typename Tloc>
	void attach_public_plus_enum_callback_new_device_found(Tloc *object, void (Tloc::*member)(const char *)) {
		_public_plus_enum_callback_new_device_found.attach(object, member);
	}
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	void attach_public_plus_enum_callback_connection_change(void (*function)(const int16_t)) {
		_public_plus_enum_callback_connection_change.attach(function);
	}
	template<typename Tloc>
	void attach_public_plus_enum_callback_connection_change(Tloc *object, void (Tloc::*member)(const int16_t)) {
		_public_plus_enum_callback_connection_change.attach(object, member);
	}
#endif



#if defined(TARGET_BYZANCE_YODAG2)
	template<typename Tloc>
	void attach_public_plus_bin_callback_tx_end(Tloc *object, void (Tloc::*member)(const bool, const BIN_TYPE)) {
		_public_plus_bin_callback_tx_end.attach(object, member);
	}
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	template<typename Tloc>
	void attach_public_plus_bin_callback_rx_end(Tloc *object, void (Tloc::*member)(const bool, const BIN_TYPE)) {
		_public_plus_bin_callback_rx_end.attach(object, member);
	}

	template<typename Tloc>
	void attach_public_plus_bin_callback_rx_start(Tloc *object, void (Tloc::*member)(void)) {
		_public_plus_bin_callback_rx_start.attach(object, member);
	}
#endif



#if defined(TARGET_BYZANCE_YODAG2)
	template<typename Tloc>
	void attach_public_plus_ping_callback_tx_finished(Tloc *object, void (Tloc::*member)(void)) {
		_public_plus_ping_callback_tx_finished.attach(object, member);
	}
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	template<typename Tloc>
	void attach_public_plus_ping_callback_rx_finished(Tloc *object, void (Tloc::*member)(const uint32_t, const uint8_t)) {
		_public_plus_ping_callback_rx_finished.attach(object, member);
	}
#endif
};


#endif /* BYZANCE_PROTOCOLPLUS_H_ */




