/*
 * DRV8870.cpp
 *
 *  Created on: 28. 1. 2019
 *      Author: martin
 */
#include "DRV8870.h"

void DRV8870::run_clockwise(){
	_drv1 = 1;
	_drv2 = 0;
}

void DRV8870::run_anticlockwise(){
	_drv1 = 0;
	_drv2 = 1;
}

void DRV8870::disable(){
	_drv1 = 0;
	_drv2 = 0;
}

void DRV8870::break_motor(){
	_drv1 = 1;
	_drv2 = 1;
}



