/*
 * ProtocolPlus.h
 *
 *  Created on: 6. 9. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLPLUS_H_
#define BYZANCE_PROTOCOLPLUS_H_

#include "byzance.h"
#include "Protocol.h"
#include "SerialProtocol.h"
#include "DevList.h"

template <class W>
class ProtocolPlus{

protected:
	W 						*_bus;
	DevList					*_p_dev_list;


	Callback<void(void)> 	byzance_callback_rx_finished;

public:
	// Konstruktor
	// ProtocolPlus<SerialProtocol>(piny na seriovku, )(
	ProtocolPlus(W *bus,  int16_t * psMyShortID, ExtMem ** _extmem){
		_p_dev_list = new DevList(*_extmem);
		_bus = bus;
		_bus->AttachExtMem(_extmem);

		// (this, &NazevTridy::JmenoFukce);
		_bus->attach_core_callback_rx_finished(this, &ProtocolPlus::core_callback_rx_finished);
	};


	void send_data(uint8_t * pucData, uint32_t ulLength, uint16_t usShortID){
		PROT_PLUS("[ProtocolPlus: send_data] len=%dB, dest_short_id=0x%04X\n", ulLength, usShortID);
		_bus->send_data(pucData, ulLength, usShortID);
	}



	void state_machine(void){
		_bus->StateMachine();
	}


	void core_callback_rx_finished(void){
		BUSDBG_UPP("   [UNKNOWN DATA TYPE]\n");
	}
	void attach_byzance_callback_rx_finished();
};



#endif /* BYZANCE_PROTOCOLPLUS_H_ */
