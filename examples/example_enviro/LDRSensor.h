/*
 * LDRSensor.h
 *
 *  Created on: 2. 11. 2018
 *      Author: martin
 */

#ifndef LDRSENSOR_H_
#define LDRSENSOR_H_

#include "mbed.h"

enum{
	LDR5516 = 0
};

class LDRSensor{
public:
	LDRSensor(PinName ain,float update_period = 0.5,char type = LDR5516):_ain(ain){
		switch(type){
		case LDR5516:
		default:
			_a = -1.434;
			_c = 4943106.86986835;
			_r1 = 470;
		}
	}

	float get_lux(){
		float u2 = 3.3*_ain.read();
		float r2 = _r1*u2/(3.3-u2);
		return pow(r2,_a)*_c;
	}

protected:
	AnalogIn _ain;
	float _a;
	float _c;
	float _r1;
};




#endif /* LDRSENSOR_H_ */
