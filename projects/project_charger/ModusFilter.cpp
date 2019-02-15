/*
 * ModusFilter.cpp
 *
 *  Created on: 28. 1. 2019
 *      Author: martin
 */

#include "ModusFilter.h"

ModusFilter::ModusFilter(int8_t start,float ratio){
	_counter = 0;
	_last = start;
	for(uint32_t i = 0; i < MODUSFILTER_DEPTH; i++){
		_array[i] = start;
	}
	_ratio = ratio;
}

void ModusFilter::add(int8_t val){
	//add element to circular buffer
	if(_counter >= MODUSFILTER_DEPTH){
		_counter = 0;
	}
	_array[_counter] = val;
	_counter++;
}

int8_t ModusFilter::get(){
	uint32_t temp = 0;
	uint32_t max = 0;
	uint32_t max_i = 0;

	//calculate number of occurs for each element in circular buffer
	for(uint32_t i = 0; i < MODUSFILTER_DEPTH; i++){
		for(uint32_t j = 0; j < MODUSFILTER_DEPTH; j++){
			if(_array[i] == _array[j]){
				temp++;
			}
		}

		//compare ith element number of occurs and actual max value
		if(temp > max){
			//if greater set as max
			max = temp;
			max_i = i;
		}

		temp = 0;
	}

	//if element with greatest number of occurs has enough number of occurs
	if(_ratio*MODUSFILTER_DEPTH <= (float)max){
		//set it as last valid value
		_last = _array[max_i];
	}

	//return last valid value
	return _last;
}

