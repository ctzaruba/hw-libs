/*
 * EC310.h
 *
 *  Created on: 21. 6. 2018
 *      Author: martin
 */

#ifndef EC310_H_
#define EC310_H_
#include "PwmDAC.h"
#include "InterruptLogger.h"
#define EC310_DIRECTION_CLOCKWISE 1
#define EC310_DIRECTION_ANTICLOCKWISE 0

#define EC310_DAC_SUPPLY 12.0
#define EC310_DAC_PERIOD 0.0001
enum{
	EC310_ERROR_OK = 0,
	EC310_ERROR_IN_ERROR_STATE,
	EC310_ERROR_IN_OFF_MODE,

};

#define EC310_DEBUGGING 1

#ifdef __INT_LOG
#undef __INT_LOG
#endif

#if EC310_DEBUGGING
#define __INT_LOG(f_, ...) InterruptLogger::log("EC310",(f_), ##__VA_ARGS__)
#else
#define __INT_LOG(f_, ...)
#endif

class EC310{
public:

	/**
	 * Constructor for motor driver.
	 *
	 * @param dac_out PWM analog output
	 * @param dir_out digital output for direction
	 * @param on_out ON/OFF output
	 * @param error_in error input
	 */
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

	/**
	 * Power off motor.
	 */
	void power_off(){
		if(_on){
			__INT_LOG("%p: powering off\n",this);
			_is_running = false;
			_speed_control = 0.0;
			_on = false;
		}
	}

	/**
	 * Power on motor.
	 */
	void power_on(){
		if(!_on){
			__INT_LOG("%p: powering on\n",this);
			_is_running = false;
			_speed_control = 2.0;
			_on = true;
		}
	}

	/*
	 * Run motor clockwise.
	 *
	 * @param speed speed of the motor (0.0 to 100.0)
	 * @return EC310_ERROR_OK if motor is running or EC310_ERROR_IN_ERROR_STATE when motor is in error state
	 */
	int run_clockwise(float speed){
		return run(speed,EC310_DIRECTION_CLOCKWISE);
	}

	/*
	 * Run motor anticlockwise.
	 *
	 * @param speed speed of the motor (0.0 to 100.0)
	 * @return EC310_ERROR_OK if motor is running or EC310_ERROR_IN_ERROR_STATE when motor is in error state
	 */
	int run_anticlockwise(float speed){
		return run(speed,EC310_DIRECTION_ANTICLOCKWISE);
	}

	/*
	 * Run motor.
	 *
	 * @param speed speed of the motor (0.0 to 100.0)
	 * @param direction direction of run
	 * @return EC310_ERROR_OK if motor is running or EC310_ERROR_IN_ERROR_STATE when motor is in error state
	 */
	int run(float speed, bool direction){
		if(_has_error){
			__INT_LOG("%p: trying to run the motor during error state\n",this);
			return EC310_ERROR_IN_ERROR_STATE;
		}
		_on = 1;	//power on motor
		_dir = direction;	//set direction
		
		if(speed <= 0){	//check speed
			__INT_LOG("%p: speed underflow - stopping\n",this);
			_is_running = false;
			_speed_control = 0.0;
			return EC310_ERROR_OK;
		}else if(speed >= 100.0){	//check speed
			__INT_LOG("%p: speed overflow - setting max speed\n",this);
			_is_running = true;
			_speed_control = 10.0;
		}else{	//speed is OK
			__INT_LOG("%p: setting voltage %f\n",this,(EC310_DAC_SUPPLY - 2.3)*speed/100.0 + 2.3);
			_is_running = true;
			_speed_control = (EC310_DAC_SUPPLY - 2.3)*speed/100.0 + 2.3;
		}
		return EC310_ERROR_OK;
	}

	/**
	 * Stop motor.
	 */
	void stop(){	//stop motor
		__INT_LOG("%p: stopping\n",this);
		_speed_control = 2.0;
		_is_running = false;
	}

	/**
	 * Check if motor is running.
	 *
	 * @return true if motor is running, false otherwise
	 */
	bool is_running(){
		return _is_running;
	}

	/**
	 * Check if motor is on.
	 *
	 * @return true if motor is on, false otherwise
	 */
	bool is_on(){
		if(_on){
			return true;
		}else{
			return false;
		}
	}

	/**
	 * Check if motor is in error state.
	 *
	 * @return true if motor is in error, false otherwise
	 */
	bool has_error(){
		return _has_error;
	}

	/**
	 * Attach error occured/released callback
	 *
	 * @param func pointer function to be called when error occured/released
	 */
	void attach_error_callback(Callback< void(bool)> func){
		_error_change_cb = callback(func);
	}

protected:
	DigitalOut _dir;
	DigitalOut _on;
	InterruptIn _error;
	PwmDAC _speed_control;

	bool _is_running;
	bool _has_error;
	//bool _direction;

	Callback<void(bool)>		_error_change_cb;

	/**
	 * Interrupt in callback that is called when error occured.
	 */
	void _error_occured_cb(){
		if(_on){
			_has_error = true;
			//printf("error occured\n");
			__INT_LOG("%p: error occured\n", this);
			if(_error_change_cb){
				_error_change_cb(true);
			}
		}
		//power_off();
	}

	/**
	 * Interrupt in callback that is called when error released.
	 */
	void _error_released_cb(){
		if(_on){
			_has_error = false;
			//printf("error released\n");
			__INT_LOG("%p: error released\n", this);

			if(_error_change_cb){
				_error_change_cb(false);
			}
		}
	}

};



#endif /* EC310_H_ */
