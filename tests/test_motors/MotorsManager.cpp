/*
 * MotorsManager.cpp
 *
 *  Created on: 23. 7. 2018
 *      Author: martin
 */
#include "MotorsManager.h"
#include "ByzanceLogger.h"
#include "byzance_debug.h"
#include "InterruptLogger.h"

constexpr bool CLV_MotorsManager_DEBUGGING = true;
constexpr DebugLevel_t CLV_MotorsManager_DEBUGGING_LEVEL = DEBUG_LEVEL_TRACE;

REGISTER_DEBUG(CLV_MotorsManager);


#define MOTORSMANAGER_DEBUGGING 1

#ifdef __INT_LOG
#undef __INT_LOG
#endif

#if MOTORSMANAGER_DEBUGGING
#define __INT_LOG(f_, ...) InterruptLogger::log("MotorsManager",(f_), ##__VA_ARGS__)
#else
#define __INT_LOG(f_, ...)
#endif


Timeout 		MotorsManager::_stop_timeout;
bool 			MotorsManager::_running_direction = false;
uint8_t			MotorsManager::_running = false;
EC310 			*MotorsManager::_motor_bot = NULL;
EC310 			*MotorsManager::_motor_top = NULL;
MotorsManager 	*MotorsManager::_owner = NULL;
bool 			MotorsManager::_initiased = false;
Timeout 		MotorsManager::_gravity_compensation_timeout;
bool 			MotorsManager::_error_state = false;
Callback<void(bool)> MotorsManager::_err_cb;


/**
 * Run up. Top motor is running and bottom motor is in off state.
 *
 * @param speed speed to run tom motor with  (0 - 100)
 */
void MotorsManager::run_up(float speed){
	if(_owner != this){	//check permission to control the motors
		__INT_LOG("instance is not your %p %p\n", this, _owner);
		return;
	}
	if(_running != MM_MotorsStopped){	//motors already running
		__INT_LOG("motors already running\n");
	}
	//set variables and run motors
	_running_direction = true;
	_running = MM_MottorsRunning;
	_motor_bot->power_off();
	_motor_top->run_anticlockwise(speed);
}

/**
 * Run down. Bottom motor is running and top motor is in off state.
 *
 * @param speed speed to bottom tom motor with (0 - 100)
 * @param periodical_break if true, top motor is periodically powered on and off to cancel gravity
 */
void MotorsManager::run_down(float speed, bool periodical_break){
	if(_owner != this){ //check permission to control the motors
		__INT_LOG("instance is not your %p %p\n", this, _owner);
		return;
	}
	if(_running != MM_MotorsStopped){ 	//motors already running
		__INT_LOG("motors already running\n");
	}

	//set variables and run motors
	_running_direction = false;
	_running = MM_MottorsRunning;
	_motor_top->power_off();
	_motor_bot->run_clockwise(speed);

	//possibly enable periodical break
	if(periodical_break){
		_gravity_compensation_timeout.attach(callback(this,&MotorsManager::_gravity_cancel), 2.5);
	}else{
		_gravity_compensation_timeout.detach();
	}

}

/**
 * Stop motors with overlap and possible stopping done callback.
 * Powered off motor is switched to on state with zero speed and after
 * overlap the second motor is stopped.
 *
 * @param overlap delay to stop second motor
 * @param done_cb function to be called when both motors stopped
 */
void MotorsManager::stop(float overlap, Callback<void(void)> done_cb ){
	if(_owner != this){
		__INT_LOG("instance is not your %p %p\n", this, _owner);
		return;
	}
	__INT_LOG("stopping with overlap %f done cb %p\n",overlap,done_cb);
	if(_running != MM_MottorsRunning){
		__INT_LOG("motors are not running or being stopped\n");
		return; 	//motors are not running
	}
	if(done_cb){	//attach done callback when set
		__INT_LOG("attaching stop done callback\n");
		_stop_done_cb = done_cb;
	}else{
		_stop_done_cb = NULL;
	}

	//switch mode to stopping mode
	_running = MM_MotorsStopping;
	_gravity_compensation_timeout.detach();

	//switch off motors
	if(_running_direction){	//running up
		_motor_top->stop();	//stop top motor
		__INT_LOG("stopping top motor\n");
		if(overlap > 0.001){	//break bottom motor with delay
			__INT_LOG("powering on bottom motor with delay %f\n",overlap);
			_stop_timeout.attach(callback(this,&MotorsManager::_motor_bot_power_on_wrap), overlap );
		}else{
			__INT_LOG("powering on bottom motor now\n",overlap);
			_motor_bot->power_on();
		}
	}else{	//running down
		_motor_bot->stop();	//break top motor
		__INT_LOG("stopping bottom motor\n");
		if(overlap > 0.001){	//break bottom motor with delay
			__INT_LOG("powering on top motor with delay %f\n",overlap);
			_stop_timeout.attach(callback(this,&MotorsManager::_motor_top_power_on_wrap), overlap );
		}else{
			__INT_LOG("powering on top motor now\n",overlap);
			_motor_top->power_on();
		}
	}
}

/**
 * Immediately stop both motors. You can be done by any instance.
 */
void MotorsManager::emergency_stop(){
	__INT_LOG("emergency stopping motors");
	_running = MM_MotorsStopped;
	_gravity_compensation_timeout.detach();
	_motor_bot->stop();
	_motor_top->stop();
	_motor_bot->power_on();
	_motor_top->power_on();
	return;
}

/*
 * Check if motors are running.
 *
 * @return true if motors are running, false if stopped or being stopped
 */
bool MotorsManager::is_running(){
	if(_owner != this){
		__INT_LOG("instance is not your %p %p\n", this, _owner);
	}
	return _running;
}

/*
 * Check if motors are running.
 *
 * @return true if motors are running up, false if stopped or being stopped
 */
bool MotorsManager::is_running_up(){
	if(_owner != this){
		__INT_LOG("instance is not your %p %p\n", this, _owner);
	}
	if(_running == MM_MottorsRunning){
		if(_running_direction){
			return true;
		}
	}
	return false;
}

/*
 * Check if motors are running.
 *
 * @return true if motors are running down, false if stopped or being stopped
 */
bool MotorsManager::is_running_down(){
	if(_owner != this){
		__ERROR("instance is not your %p %p\n", this, _owner);
	}
	if(_running == MM_MottorsRunning){
		if(!_running_direction){
			return true;
		}
	}
	return false;
}

/**
 * Power on motors
 */
void MotorsManager::power_on(){
	__INT_LOG("power_on called\n");
	if(_owner != this){
		__ERROR("instance is not your %p %p\n", this, _owner);
		return;
	}
	_motor_bot->power_on();
	_motor_top->power_on();
}

/**
 * Power off motors
 */
void MotorsManager::power_off(){
	__INT_LOG("power_off called\n");
	if(_owner != this){
		__ERROR("instance is not your %p %p\n", this, _owner);
		return;
	}
	_motor_bot->power_off();
	_motor_top->power_off();
}

/**
 * Lock control instance to control the motors.
 *
 * @return 0 on success, -1 when motors are already controlled by other instance
 */
int32_t MotorsManager::lock(uint32_t millisec){
	__INT_LOG(" lock called\n");
	if(_owner == NULL || _owner == this){
		__WARNING("locking instance %p\n",this);
		_owner = this;
		return 0;
	}else{
		__ERROR("already owned\n");
		return -1;
	}
	//_lock.wait(millisec);
}

/**
 * Check if instance controls the motors.
 *
 * @return true when instance controls the motors, false otherwise
 */
bool MotorsManager::is_controlled(){
	if(_owner == this)
		return true;
	return false;
}

/**
 * Unlock instance for motor control. Motors are emergency stopped on unlock.
 *
 * @return 0 on success unlock,  -1 when motors are not controlled by this instance
 */
int MotorsManager::unlock(){
	__INT_LOG("unlock called\n");
	if(_owner == this){
		emergency_stop();
		_owner = NULL;
		return 0;
	}
	return -1;
	//_lock.release();
}

/**
 * Wrapper for delayed stop. ISR context-
 */
void MotorsManager::_motor_bot_stop_wrap(){
	__INT_LOG("_motor_bot_stop_wrap called\n");
	//switch to stopped mode
	_running = MM_MotorsStopped;

	//call stop done cb when set
	if(_stop_done_cb){
		__INT_LOG("calling stop done callback\n");
		_stop_done_cb.call();
		//unset stop done cb
		_stop_done_cb = NULL;
	}
	_motor_bot->stop();
};

/**
 * Wrapper for delayed power on. ISR context-
 */
void MotorsManager::_motor_bot_power_on_wrap(){
	__INT_LOG("_motor_bot_power_on_wrap called\n");
	//switch to stopped mode
	_running = MM_MotorsStopped;

	//call stop done cb when set
	if(_stop_done_cb){
		__INT_LOG("calling stop done callback\n");
		_stop_done_cb.call();
		//unset stop done cb
		_stop_done_cb = NULL;
	}
	_motor_bot->power_on();
};

/**
 * Wrapper for delayed power on. ISR context-
 */
void MotorsManager::_motor_top_power_on_wrap(){
	__INT_LOG("_motor_top_power_on_wrap called\n");
	//switch to stopped mode
	_running = MM_MotorsStopped;

	//call stop done cb when set
	if(_stop_done_cb){
		__INT_LOG("calling stop done callback\n");
		_stop_done_cb.call();
		//unset stop done cb
		_stop_done_cb = NULL;
	}
	_motor_top->power_on();
};

/**
 * Wrapper for delayed stop. ISR context-
 */
void MotorsManager::_motor_top_stop_wrap(){
	__INT_LOG("_motor_top_stop_wrap called\n");
	//switch to stopped mode
	_running = MM_MotorsStopped;

	//call stop done cb when set
	if(_stop_done_cb){
		__INT_LOG("calling stop done callback\n");
		_stop_done_cb.call();
		//unset stop done cb
		_stop_done_cb = NULL;
	}
	_motor_top->stop();
};

void MotorsManager::_gravity_cancel(){
	static bool phase = 1;
	if(_running != MM_MottorsRunning){
		return;
	}
	if(phase){
		phase = 0;
		_motor_top->power_on();
		_gravity_compensation_timeout.attach(callback(this,&MotorsManager::_gravity_cancel), 0.005);
	}else{
		phase = 1;
		_motor_top->power_off();
		_gravity_compensation_timeout.attach(callback(this,&MotorsManager::_gravity_cancel), 3.0);
	}
}

void MotorsManager::_motor_error_cb(bool occ_nrel){
	if(occ_nrel){
		__INT_LOG("motor error occured\n");
		_error_state = true;
	}else{
		__INT_LOG("motor error released\n");
		_error_state = false;
	}

	if(_err_cb){
		_err_cb.call(_error_state);
	}
}

void MotorsManager::attach_error_cb(Callback<void(bool)> func){
	_err_cb = callback(func);
}


