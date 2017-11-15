/*
 * RollerDrive.cpp
 *
 *  Created on: 10. 11. 2017
 *      Author: Viktor
 */


#include "RollerDrive.h"


RollerDrive::RollerDrive(void){
	_expander = new PCA9536(X07,X06);
	_expander->set_value(0);
	Thread::wait(20);
	_expander->set_all_outputs();
}


uint8_t RollerDrive::set_poster(uint8_t num){

	return 0;
}



uint8_t RollerDrive::stop(void){
	// Turn off all relays -> stop all drives
	uint8_t tmp = _expander->set_value(0b0000);
	//printf("RollerDrive: %d\n",tmp);
	return tmp;
}

uint8_t RollerDrive::run_forward(void){
	// Prepare value and set all realys at one time
	uint8_t tmp = _expander->set_value((0 << ROLLUP_TOP_RELAY_DIR) + (1 << ROLLUP_TOP_RELAY_RUN) + (0 << ROLLUP_BOTTOM_RELAY_DIR) + (1 << ROLLUP_BOTTOM_RELAY_RUN));
	//printf("RollerDrive: %d\n",tmp);
	return tmp;
}

uint8_t RollerDrive::run_backward(void){
	// Prepare value and set all realys at one time
	uint8_t tmp = _expander->set_value((1 << ROLLUP_TOP_RELAY_DIR) + (1 << ROLLUP_TOP_RELAY_RUN) + (1 << ROLLUP_BOTTOM_RELAY_DIR) + (1 << ROLLUP_BOTTOM_RELAY_RUN));
	//printf("RollerDrive: %d\n",tmp);
	return tmp;
}

