/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/*
 * File:   SerialPckt.h
 * Author: Viktor
 *
 * Created on 24. června 2016, 11:35
 */

#ifndef SERIALPCKT_H
#define SERIALPCKT_H

#define RS485_RX	(0)
#define RS485_TX	(1)


#include "mbed.h"
#include "ProtocolPckt.h"
#include "ProtocolDefinitions.h"
#include "ProtocolTimeout.h"
#include "ProtocolBase.h"
#include "ProtocolBasePckt.h"
#include "ProtocolBasePcktBuff.h"

#include "ProtocolDriverBase.h"

#ifndef SERIAL_PCKT_DEBUGGING
#define SERIAL_PCKT_DEBUGGING_LEVEL			DEBUG_LEVEL_NONE
#endif

#if SERIAL_PCKT_DEBUGGING
	#if SERIAL_PCKT_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define SERIAL_PCKT_LOG(...);			ByzanceLogger::log(__VA_ARGS__);
	#else
		#define SERIAL_PCKT_LOG(...);			{}
	#endif

	#if SERIAL_PCKT_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define SERIAL_PCKT_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define SERIAL_PCKT_ERROR(...);		{}
	#endif

	#if SERIAL_PCKT_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define SERIAL_PCKT_WARNING(...);		ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define SERIAL_PCKT_WARNING(...);		{}
	#endif

	#if SERIAL_PCKT_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define SERIAL_PCKT_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define SERIAL_PCKT_INFO(...);		{}
	#endif

	#if SERIAL_PCKT_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define SERIAL_PCKT_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define SERIAL_PCKT_DEBUG(...);		{}
	#endif

	#if SERIAL_PCKT_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define SERIAL_PCKT_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define SERIAL_PCKT_TRACE(...);		{}
	#endif

#else
	#define SERIAL_PCKT_LOG(...);				{}
	#define SERIAL_PCKT_ERROR(...);			{}
	#define SERIAL_PCKT_WARNING(...);			{}
	#define SERIAL_PCKT_INFO(...);			{}
	#define SERIAL_PCKT_DEBUG(...);			{}
	#define SERIAL_PCKT_TRACE(...);			{}
#endif

// maximum is 8 by implementation (sizeof _writeable_history)
// integration window size for writeable function (in ms)
#define WRITEABLE_TIMEOUT_BUS		3

// how often is ticker called
#define TICKER_PERIOD_MS			1

class SerialPckt: public ProtocolDriverBase {

public:
	SerialPckt(PinName tx, PinName rx, uint32_t uiBaudrate, PinName dir);

	void 						attach_working_pckt_buff(ProtocolBasePcktBuff * pckt_buffer_loc);

	int							send_pckt(uint8_t * pcData, uint16_t uiLength, WritableTypeEnumTypeDef check_writeable = WRITABLE_TYPE_DEF);
	void 						clear_working_pckt(void);
	ProtocolTimeout *			get_timeout(void);
	bool						is_ready(void);

	bool 						writeable(WritableTypeEnumTypeDef type);

protected:
	ProtocolBasePckt 			* _pckt_working;
	ProtocolTimeout 			* _timeout;
	ProtocolBasePcktBuff 		* _pckt_buffer;

    Ticker						*_writeable_ticker;

    // incremented with every incomming character via ISR
    // cleared by ticker
    uint32_t					_writeable_cnt;

    // history of bus writeable flags
    // last WRITEABLE_TIMEOUT_BUS bits corresponds to bus "writeable" history
    char						_writeable_history;

	DigitalOut 					* _dir;
	Serial						* _serial;

	/*
	 * called internally by serial rx interrupt
	 */
	void 						isr(void);

	/*
	 * called periodically by internal ticker
	 * used for writeable() detection
	 */
	void						ticker_handler();

};

#endif /* SERIALPCKT_H */




