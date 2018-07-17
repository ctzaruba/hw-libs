/*
 * PwmDAC.h
 *
 *  Created on: 21. 6. 2018
 *      Author: martin
 */
#include "mbed.h"
#ifndef PWMDAC_H_
#define PWMDAC_H_

class PwmDAC: public PwmOut{
public:
	PwmDAC(PinName pwm_out,float supply_vlotage = 3.3,float period = 0.02): PwmOut(pwm_out){
		PwmOut::period(period);
		_max_voltage = abs(supply_vlotage);
	}

	void write(float voltage){
		if(voltage > _max_voltage){
			PwmOut::write(1.0);
			return;
		}
		if(voltage <= 0.0){
			PwmOut::write(0);
			return;
		}
		PwmOut::write(voltage/_max_voltage);

	}

	PwmDAC& operator= (float value) {
        write(value);
        return *this;
    }

protected:
	float _max_voltage;
};



#endif /* PWMDAC_H_ */
