#ifndef BYZ_SER_H
#define BYZ_SER_H

#define DRAT

#include "mbed.h"
#include "Protocol.h"




class ByzSer: public Protocol, public Serial{
public:
	uint8_t x, y;


	// Konstruktor tridy
	ByzSer(PinName tx, PinName rx, int uiBaudrate) :Serial(tx, rx), Protocol(55){
		printf("Init baudrate=%d\n\r", uiBaudrate);

		Serial::baud(uiBaudrate);

		x = uiBaudrate;
		y = 11;
	};

private:
	uint8_t aaa;
};


#endif
