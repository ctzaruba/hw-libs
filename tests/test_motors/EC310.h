/*
 * EC310.h
 *
 *  Created on: 21. 6. 2018
 *      Author: martin
 */

#ifndef EC310_H_
#define EC310_H_
#include "PwmDAC.h"
#define EC310_DIRECTION_CLOCKWISE 1
#define EC310_DIRECTION_ANTICLOCKWISE 0

#define EC310_DAC_SUPPLY 12.0
#define EC310_DAC_PERIOD 0.0001
enum{
	EC310_ERROR_OK = 0,
	EC310_ERROR_IN_ERROR_STATE,
	EC310_ERROR_IN_OFF_MODE,

};
class EC310{
public:
	EC310(PinName dac_out, PinName dir_out, PinName on_out, PinName error_in):
		_speed_control(dac_out,EC310_DAC_SUPPLY , EC310_DAC_PERIOD), _dir(dir_out), _on(on_out), _error(error_in){
		_speed_control = 0.0;	//set output voltage to zero
		_is_running = false;
		_dir = EC310_DIRECTION_CLOCKWISE;	//set default direction
		_on = 1;	//finally on the motor
		wait_us(100);
		if(_error.read()){
			_has_error = true;
		}else{
			_has_error = false;
		}
		_error.rise(callback(this,&EC310::_error_occured_cb));
		_error.fall(callback(this,&EC310::_error_released_cb));
	}

	void power_off(){
		if(_on){
			printf("powering off\n");
			_is_running = false;
			_speed_control = 0.0;
			_on = false;
		}
	}

	void power_on(){
		if(!_on){
			printf("powering on\n");
			_is_running = false;
			_speed_control = 2.0;
			_on = true;
		}
	}

	int run_clockwise(float speed){
		return run(speed,EC310_DIRECTION_CLOCKWISE);
	}

	int run_anticlockwise(float speed){
		return run(speed,EC310_DIRECTION_ANTICLOCKWISE);
	}

	int run(float speed, bool direction){
		if(_has_error){
			printf("trying to run the motor during error state\n");
			return EC310_ERROR_IN_ERROR_STATE;
		}
		_on = 1;
		_dir = direction;
		
		if(speed <= 0){
			printf("underflow - stopping\n");
			_is_running = false;
			_speed_control = 0.0;
			return EC310_ERROR_OK;
		}else if(speed >= 100.0){
			printf("overflow - setting max speed\n");
			_is_running = true;
			_speed_control = 10.0;
		}else{
			printf("setting voltage %f\n",(EC310_DAC_SUPPLY - 2.3)*speed/100.0 + 2.3);
			_is_running = true;
			_speed_control = (EC310_DAC_SUPPLY - 2.3)*speed/100.0 + 2.3;
		}
		return EC310_ERROR_OK;
	}

	void stop(){
		printf("stopping motor\n");
		_speed_control = 2.0;
		_is_running = false;
	}

	bool is_running(){
		return _is_running;
	}

	bool is_on(){
		if(_on){
			return true;
		}else{
			return false;
		}
	}

	bool has_error(){
		return _has_error;
	}

	void attach_error_callback(Callback< void(bool)> func){
		_error_cahnge_cb = callback(func);
	}

protected:
	DigitalOut _dir;
	DigitalOut _on;
	InterruptIn _error;
	PwmDAC _speed_control;

	bool _is_running;
	bool _has_error;
	//bool _direction;

	Callback<void(bool)>		_error_cahnge_cb;

	void _error_occured_cb(){
		if(_on){
			_has_error = true;
			//printf("error occured\n");
			if(_error_cahnge_cb){
				_error_cahnge_cb(true);
			}
		}
		//power_off();
	}
	void _error_released_cb(){
		if(_on){
			_has_error = false;
			//printf("error released\n");
			if(_error_cahnge_cb){
				_error_cahnge_cb(false);
			}
		}
	}

};



#endif /* EC310_H_ */
