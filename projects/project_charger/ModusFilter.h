/*
 * MedianFilter.h
 *
 *  Created on: 14. 11. 2018
 *      Author: martin
 */

#ifndef MODUSFILTER_H_
#define MODUSFILTER_H_

#define MEDIANFILTER_DEPTH 10

class ModusFilter{
public:
	ModusFilter(int8_t start,float ratio){
		_counter = 0;
		_last = start;
		for(uint32_t i = 0; i < MEDIANFILTER_DEPTH; i++){
			_array[i] = start;
		}
		_ratio = ratio;
	}

	void add(int8_t val){
		//add element to circular buffer
		if(_counter >= MEDIANFILTER_DEPTH){
			_counter = 0;
		}
		_array[_counter] = val;
		_counter++;
	}

	int8_t get(){
		uint32_t temp = 0;
		uint32_t max = 0;
		uint32_t max_i = 0;

		//calculate number of occurs for each element in circular buffer
		for(uint32_t i = 0; i < MEDIANFILTER_DEPTH; i++){
			for(uint32_t j = 0; j < MEDIANFILTER_DEPTH; j++){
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
		if(_ratio*MEDIANFILTER_DEPTH <= (float)max){
			//set it as last valid value
		    _last = _array[max_i];
		}

		//return last valid value
		return _last;
	}


protected:
	int8_t _array[MEDIANFILTER_DEPTH];
	int8_t _last;
	float _ratio;
	uint32_t _counter;
};




#endif /* MODUSFILTER_H_ */
