/*
 * MedianFilter.h
 *
 *  Created on: 14. 11. 2018
 *      Author: martin
 */


#ifndef MODUSFILTER_H_
#define MODUSFILTER_H_

#include "mbed.h"

#define MODUSFILTER_DEPTH 10

class ModusFilter{
public:
	ModusFilter(int8_t start,float ratio);

	void add(int8_t val);

	int8_t get();


protected:
	int8_t _array[MODUSFILTER_DEPTH];
	int8_t _last;
	float _ratio;
	uint32_t _counter;
};




#endif /* MODUSFILTER_H_ */
