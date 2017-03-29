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
//#include "ProtocolBasePcktBuff.h"

#include "Countdown.h"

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

class ProtocolBase;

class SerialPckt: public ProtocolDriverBase {

public:
	SerialPckt(PinName tx, PinName rx, uint32_t uiBaudrate, PinName dir);
	bool is_ready(void);

	int							send_pckt(uint8_t *data, uint16_t len, uint32_t timeout = 10);

	bool 						writeable(uint32_t timeout_us = 100);

	int rcvd_packet(uint8_t *data, uint16_t len);

	void data_ready();

protected:
	//ProtocolBasePckt 			* _pckt_working;

	//ProtocolBasePcktBuff 		* _pckt_buffer;

	// is cleared
	// - before new packet is sent
	// - when first byte of new packet has arrived
    Timer						_rx_timer;
    //Timer						_tx_timer;

	DigitalOut 					* _dir;
	Serial						* _serial;

	// double buffer
	ProtocolBasePckt			_buff_borys[2];
	// buffer selector
	bool						_buff_working;

	/*
	 * called internally by serial rx interrupt
	 */
	void 						isr(void);

	// Called when new data are received
	Callback<void(void)> 		_data_ready;

	// Called when corrupted data detected on bus
	Callback<void(int)> 		_data_error;

	void attach_data_ready(void (*function)(void));
	void attach_data_ready(ProtocolBase *object, void (ProtocolBase::*member)(void));

	void attach_data_error(void (*function)(int));
	void attach_data_error(ProtocolBase *object, void (ProtocolBase::*member)(int));

};

#endif /* SERIALPCKT_H */




