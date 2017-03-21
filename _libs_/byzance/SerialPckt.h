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

#define WRITEABLE_TIMEOUT_BUS		2

class SerialPckt: public ProtocolDriverBase {

public:
	SerialPckt(PinName tx, PinName rx, uint32_t uiBaudrate, PinName dir);
	void 						attach_working_pckt_buff(ProtocolBasePcktBuff * pckt_buffer_loc);
	uint8_t						send_pckt(uint8_t * pcData, uint16_t uiLength);
	void 						clear_working_pckt(void);
	ProtocolTimeout *			get_timeout(void);
	bool						is_ready(void);

	bool 						writeable();

protected:
	ProtocolBasePckt 			* _pckt_working;
	ProtocolTimeout 			* _timeout;
	ProtocolBasePcktBuff 		* _pckt_buffer;

	// incremented with every incomming character via ISR
	uint32_t					_writeable_cnt;
    Ticker						*_writeable_ticker;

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




