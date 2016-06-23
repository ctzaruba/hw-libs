#ifndef BYZ_WRLS_H
#define BYZ_WRLS_H

#define WRLSK

#include "mbed.h"
#include "Protocol.h"



class ByzWrls: public Protocol, public Serial{
public:
	uint8_t x, y;


	ByzWrls(PinName tx, PinName rx, int uiBaudrate) :Serial(tx, rx), Protocol(888){
		printf("Init WRLS baudrate=%d\n\r", uiBaudrate);

		Serial::baud(uiBaudrate);

		x = uiBaudrate;
		y = 777;
	};

private:
	uint8_t aaa;
};


#endif
