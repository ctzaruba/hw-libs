/*
 * DRV8870.h
 *
 *  Created on: 8. 11. 2018
 *      Author: martin
 */

#ifndef DRV8870_H_
#define DRV8870_H_

#include "mbed.h"

class DRV8870{
public:
	DRV8870(PinName drv1, PinName drv2): _drv1(drv1),_drv2(drv2){
		_drv1 = 0;
		_drv2 = 0;
	}

	void run_clockwise(){
		_drv1 = 1;
		_drv2 = 0;
	}

	void run_anticlockwise(){
		_drv1 = 0;
		_drv2 = 1;
	}

	void disable(){
		_drv1 = 0;
		_drv2 = 0;
	}

	void break_motor(){
		_drv1 = 1;
		_drv2 = 1;
	}

protected:
	DigitalOut _drv1;
	DigitalOut _drv2;
};



#endif /* DRV8870_H_ */
