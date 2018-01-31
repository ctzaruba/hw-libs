/*
 * PCA9536.cpp
 *
 *  Created on: 18. 10. 2017
 *      Author: martin
 */
#include "PCA9536.h"

PCA9536::PCA9536(PinName sda, PinName scl)  : _i2c(sda, scl) {

};

int PCA9536::set_all_outputs(){
	return _write_reg(PCA9536_REG_CONFIGURATION, 0);
}

int PCA9536::set_all_inputs(){
	return _write_reg(PCA9536_REG_CONFIGURATION, 0xff);
}

int PCA9536::set_value(uint8_t value){
	return _write_reg(PCA9536_REG_OUTPUT, value&0xFF);
}

int PCA9536::set_output(uint8_t pin){
	if(pin >= PCA9536_PINS){	//check if pin is valid
		return -2;
	}
	uint8_t temp;
	int rc = _read_reg(PCA9536_REG_CONFIGURATION, &temp);	//read current value
	if(rc != 0)
		return rc;
	uint8_t mask=~(1<<pin);
	rc = _write_reg(PCA9536_REG_CONFIGURATION, temp&mask);	//set pin direction to 0
	return rc;
}

int PCA9536::set_input(uint8_t pin){
	if(pin >= PCA9536_PINS){	//check if pin is valid
		return -2;
	}
	uint8_t temp;
	int rc = _read_reg(PCA9536_REG_CONFIGURATION,&temp);	//read current value
	if(rc != 0)
		return rc;
	uint8_t mask=1<<pin;
	rc = _write_reg(PCA9536_REG_CONFIGURATION, temp|mask);	//set pin direction to 1
	return rc;
}

int PCA9536::set_value(uint8_t pin, uint8_t value){
	if(pin >= PCA9536_PINS){	//check if pin is valid
		return -2;
	}
	uint8_t temp;
	int rc = _read_reg(PCA9536_REG_OUTPUT, &temp);	//read current value
	if(value){
		uint8_t mask=1<<pin;
		_write_reg(PCA9536_REG_OUTPUT, temp|mask);	//set pin to 1
	}else{
		uint8_t mask=~(1<<pin);
		_write_reg(PCA9536_REG_OUTPUT, temp&mask);	//set pin to 0
	}
	return rc;
}

int PCA9536::get_value(uint8_t *value){
	return _read_reg(PCA9536_REG_INPUT, value);
}

int PCA9536::get_value(uint8_t pin, uint8_t *value){
	uint8_t val;
	int rc = _read_reg(PCA9536_REG_INPUT, &val);
	uint8_t mask=1<<pin;
	if(mask&val){
		*value=1;
	}else{
		*value=0;
	}
	return rc;
}

int PCA9536::_write_reg(uint8_t reg, uint8_t val){
	uint8_t cmd[2];
	cmd[0]=reg;
	cmd[1]=val;
	return _i2c.write(PCA9536_ADDR, (char*)cmd, 2);
};

int PCA9536::_read_reg(uint8_t reg, uint8_t *val){
	int8_t rc = _i2c.write(PCA9536_ADDR,(char*)&reg,1,1);
	if(rc != 0){
		return rc;
	}
	rc = _i2c.read(PCA9536_ADDR, (char*)val, 1);
	return rc;
}

