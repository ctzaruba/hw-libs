#include "HDLC.h"

REGISTER_DEBUG(HDLC);

HDLC::HDLC(PinName TX, PinName RX, PinName dir): _serial(TX, RX), _dir(dir){

	_serial.attach(callback(this, &HDLC::received_char), Serial::RxIrq);

	_serial.baud(921600);

	// low	- receive
	// high - send
	_dir = 0;
}

void HDLC::baud(int baud){
	_serial.baud(baud);
}



void HDLC::received_char(){


}

