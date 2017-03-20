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

#define WRITEABLE_TIMEOUT_BUS		2

class SerialPckt: public ProtocolDriverBase {
protected:
	ProtocolBasePckt 			* _pckt_working;
	ProtocolTimeout 			* _timeout;
	ProtocolBasePcktBuff 		* _pckt_buffer;

	// incremented with every incomming character via ISR
	uint32_t					_writeable_cnt;
    Timer						*_writeable_timer;

	DigitalOut 					* _dir;
	Serial						* _serial;

	void 						isr(void);

public:
	SerialPckt(PinName tx, PinName rx, uint32_t uiBaudrate, PinName dir);
	void 						attach_working_pckt_buff(ProtocolBasePcktBuff * pckt_buffer_loc);
	uint8_t						send_pckt(uint8_t * pcData, uint16_t uiLength);
	void 						clear_working_pckt(void);
	ProtocolTimeout *			get_timeout(void);
	bool						is_ready(void);

	bool 						writeable();
};

#endif /* SERIALPCKT_H */




