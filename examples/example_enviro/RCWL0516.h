/*
 * RCWL0516.h
 *
 *  Created on: 2. 11. 2018
 *      Author: martin
 */

#ifndef RCWL0516_H_
#define RCWL0516_H_

#include "mbed.h"

class RCWL0516{
public:
	RCWL0516(PinName out, EventQueue* q = NULL, PinName dbg_led=NC):led(dbg_led), _int(out), _lock(1){
		_index=0;
		led = 1;
		_int.rise(callback(this,&RCWL0516::_motion_detected));
		_int.fall(callback(this,&RCWL0516::_motion_released));
		if(q == NULL){
			_collector.attach( callback(this,&RCWL0516::_take_sample), 1.0 );
		}else{
			q->call_every(1000, callback(this,&RCWL0516::_take_sample) );
		}
	}

	float get_motion(){
		float res = 0.0;
		_lock.wait();
		for(uint32_t i = 0; i < sizeof(_samples); i++ ){
			if(_samples[i]){
				res += 1.0;
			}
		}
		_lock.release();
		res = res/sizeof(_samples);
		return res;

	}

protected:
	InterruptIn _int;
	DigitalOut led;
	Ticker _collector;
	bool _samples[60];
	bool _motion;
	uint32_t _index;
	Semaphore _lock;

	void _motion_detected(){
		led = 0;
		_motion = 1;
	}

	void _motion_released(){
		led = 1;
		_motion = 0;
	}

	void _take_sample(){
		int32_t ret  = _lock.wait(0);
		if( ret < 0 ){
			return;
		}
		_samples[_index] = _motion;
		_lock.release();
		_index++;
		if(_index >= sizeof(_samples)){
			_index = 0;
		}
	}
};




#endif /* RCWL0516_H_ */
