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
#define PWMDAC_PERIOD 	0.005

class PwmDAC: public PwmOut{
public:
	PwmDAC(PinName pwm_out,float supply_vlotage = 3.3,float period = 0.02): PwmOut(pwm_out){
		PwmOut::period(period);
		_max_voltage = abs(supply_vlotage);
		_val = 0;
		_val_n1 = 0;
	}

	void write(float voltage){
		_tick.detach();
		if(voltage > _max_voltage){
			_val = 1.0;//PwmOut::write(1.0);
			return;
		}else if(voltage <= 0.0){
			_val = 0.0;//PwmOut::write(0);
			return;
		}else{
			_val = voltage/_max_voltage;//PwmOut::write(voltage/_max_voltage);
		}
		_tick.attach( callback(this, &PwmDAC::_ticker_call), PWMDAC_PERIOD );

	}

	PwmDAC& operator= (float value) {
        write(value);
        return *this;
    }

protected:

	void _ticker_call(){
		_val_n1 = PWMDAC_RATIO*_val + (1-PWMDAC_RATIO)*_val_n1;
		if( abs(_val_n1 - _val) < 0.05*_val ){ 	//if difference is lower than 5%
			_val_n1 = _val;						//write value exactly and detach
			_tick.detach();
		}
		PwmOut::write(_val_n1);
	}

	Ticker _tick;
	float _val;
	float _val_n1;
	float _max_voltage;
};



#endif /* PWMDAC_H_ */
