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

	void run_clockwise();

	void run_anticlockwise();

	void disable();

	void break_motor();

protected:
	DigitalOut _drv1;
	DigitalOut _drv2;
};



#endif /* DRV8870_H_ */
