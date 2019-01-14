/*
 * RGBModule.cpp
 *
 *  Created on: 14. 6. 2018
 *      Author: martin
 */
#include "RGBModule.h"


void RGBModule::set(uint8_t color, uint32_t sequence){
	_data_protect.wait(0);
	int32_t ret = _data_protect.wait(10);
	if(ret<0){
		printf("error locking data - interrupt holds it\n");
		return;
	}
	if(color != _color || sequence != _sequence)
		_data_changed = 1;
	_sequence = sequence;
	_color = color;
	_data_protect.release();
}

uint8_t RGBModule::_get_color(uint8_t color){
	if(_inverted){
		return (~color)&0x7;
	}else{
		return color&0x7;
	}
}

void RGBModule::_update(){
	static uint8_t counter = 0;

	int32_t ret  = _data_protect.wait(0);
	if( ret < 0 ){
		return;
	}
	if(_data_changed){
		counter = 0;
		_data_changed = 0;
	}
	uint32_t sequence = _sequence;
	uint8_t color = _color;
	_data_protect.release();

	if( sequence & (1 << counter) ){
		_rgb_bus[0] = _get_color(color)&1;
		_rgb_bus[1] = _get_color(color)&2;
		_rgb_bus[2] = _get_color(color)&4;
	}else{
		_rgb_bus[0] = _get_color(LED_COLOR_BLACK)&1;
		_rgb_bus[1] = _get_color(LED_COLOR_BLACK)&2;
		_rgb_bus[2] = _get_color(LED_COLOR_BLACK)&4;
	}
	counter++;
	uint8_t highest_bit=0;
	while(sequence>>highest_bit){
		highest_bit++;
	}
	if(counter == highest_bit){
		counter=0;
	}
}



