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

public:
	// Konstruktor
	// ProtocolPlus<SerialProtocol>(piny na seriovku, )(
	ProtocolPlus(PinName tx, PinName rx, uint32_t uiBaudrate, PinName dir, int16_t * psMyShortID, ExtMem ** _extmem){
		_p_dev_list = new DevList(*_extmem);
		_bus = new SerialProtocol(rx, tx, uiBaudrate, dir, psMyShortID);
		_bus->AttachExtMem(_extmem);
	};

	ProtocolPlus(PinName mosi, PinName miso, PinName sck, PinName csn, PinName ce, PinName pwr, PinName txe, PinName dr, PinName am, PinName cd, int16_t * psMyShortID, ExtMem ** _extmem){
		_p_dev_list = new DevList(*_extmem);
		_bus = new WirelessProtocol(mosi, miso, sck, csn, ce, pwr, txe, dr, am, cd,  psMyShortID);
		_bus->AttachExtMem(_extmem);
	};
};



#endif /* BYZANCE_PROTOCOLPLUS_H_ */
