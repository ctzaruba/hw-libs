/*
 * MHZ19B.h
 *
 *  Created on: 1. 11. 2018
 *      Author: martin
 */

#ifndef MHZ19B_H_
#define MHZ19B_H_

#include "mbed.h"

class MHZ19B{
public:
	MHZ19B(PinName pwm_in, PinName dbg_led = NC): _int(pwm_in),_led(dbg_led){
		_ppm = -1.0;
		_int.rise( callback(this,&MHZ19B::_rise) );
		_int.fall( callback(this,&MHZ19B::_fall) );
	}

	float get_ppm(){
		return _ppm;
	}


protected:
	void _fall(){
		_led=0;
		_low.start();
		_high.stop();
	};

	void _rise(){
		_led=1;
		_low.stop();
		if(abs(_high.read() + _low.read() - 1.004) < 0.05){	//update ppm only if measured period is valid (1004 ms +- 5%)
			_ppm = 5000.0 * (_high.read() - 0.002)/(_high.read() + _low.read() - 0.004);
		}
		_low.reset();
		_high.reset();
		_high.start();
	}

	Timer _high;
	Timer _low;
	float _ppm;
	InterruptIn _int;
	DigitalOut _led;



};



#endif /* MHZ19B_H_ */
