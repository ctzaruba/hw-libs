/*
 * PwmDAC.h
 *
 *  Created on: 21. 6. 2018
 *      Author: martin
 */
#include "mbed.h"
#ifndef PWMDAC_H_
#define PWMDAC_H_

#define PWMDAC_RATIO 	0.05
#define PWMDAC_PERIOD 	0.015



class PwmDAC: public PwmOut{
public:
	PwmDAC(PinName pwm_out,float supply_vlotage = 3.3,float period = 0.02): PwmOut(pwm_out){
		PwmOut::period(period);
		_max_voltage = abs(supply_vlotage);
		_val = 0;
		_val_n1 = 0;
		_s_counter = 1;
		_s_start_val = 0.0;
	    _s_tgt_val = 0.0;
	}

	void write(float voltage){
		_tick.detach();
		float desired_val;
		if(voltage > _max_voltage){
			desired_val = 1.0;//PwmOut::write(1.0);
			//return;
		}else if(voltage <= 0.0){
			desired_val = 0.0;//PwmOut::write(0);
			//return;
		}else{
			desired_val = voltage/_max_voltage;//PwmOut::write(voltage/_max_voltage);
		}
	    _s_counter = 1;
	    _s_start_val = _val_n1;
	    _s_tgt_val = desired_val;
		_tick.attach( callback(this, &PwmDAC::_ticker_call), PWMDAC_PERIOD );

	}

	PwmDAC& operator= (float value) {
        write(value);
        return *this;
    }

protected:

	void _ticker_call(){
		_val_n1 = _s_start_val + (_s_tgt_val - _s_start_val)/(1.0 + pow(4500.0,(4.0 + 13.0 - _s_counter)/26.0) );
		_s_counter++;
		if(_s_counter > 36){
			_s_counter = 1;
			_val_n1 = _s_tgt_val;
			_tick.detach();
		}
		/*
		_val_n1 = PWMDAC_RATIO*_val + (1-PWMDAC_RATIO)*_val_n1;
		if( abs(_val_n1 - _val) < 0.05*_val ){ 	//if difference is lower than 5%
			_val_n1 = _val;						//write value exactly and detach
			_tick.detach();
		}*/
		PwmOut::write(_val_n1);
	}

	Ticker _tick;
	float _val;
	float _val_n1;
	float _max_voltage;

	int _s_counter = 1;
	float _s_tgt_val = 0.0;
	float _s_start_val = 0.0;
};



#endif /* PWMDAC_H_ */
