/*
 * SocketLocker.cpp
 *
 *  Created on: 28. 1. 2019
 *      Author: martin
 */

#include "SocketLocker.h"
#include "byzance_debug.h"

constexpr bool SocketLocker_DEBUGGING = true;
constexpr DebugLevel_t SocketLocker_DEBUGGING_LEVEL = DEBUG_LEVEL_TRACE;
REGISTER_DEBUG(SocketLocker);

SocketLocker::SocketLocker(PinName drv1, PinName drv2, PinName lock_det):_motor(drv1,drv2),_lock_det(lock_det){
	//unlock
	_state = LOCKER_STATE_INITIATING;
	_motor.run_clockwise();
	_timeout.attach(callback(this,&SocketLocker::_lock_timeout),SOCKET_LOCKER_LOCK_TIME);
}

int SocketLocker::lock(){
	if(_state ==  LOCKER_STATE_LOCKING || _state ==  LOCKER_STATE_UNLOCKING || _state ==  LOCKER_STATE_INITIATING){
		__ERROR("cant lock motor - in progress\n");
		return -1;
	}
	if(_state ==  LOCKER_STATE_LOCKED){
		__ERROR("cant lock motor - already locked\n");
		return -2;
	}
	_state = LOCKER_STATE_LOCKING;
	__TRACE("running motor anticlockwise\n");
	_motor.run_anticlockwise();
	_timeout.attach(callback(this,&SocketLocker::_lock_timeout),SOCKET_LOCKER_LOCK_TIME);
	return 0;
}

int SocketLocker::unlock(){
	if(_state ==  LOCKER_STATE_LOCKING || _state ==  LOCKER_STATE_UNLOCKING || _state ==  LOCKER_STATE_INITIATING){
		__ERROR("cant unlock motor - in progress\n");
		return -1;
	}
	if(_state ==  LOCKER_STATE_UNLOCKED){
		__ERROR("cant unlock motor - already unlocked\n");
		return -2;
	}
	_state = LOCKER_STATE_UNLOCKING;
	__TRACE("running motor clockwise\n");
	_motor.run_clockwise();
	_timeout.attach(callback(this,&SocketLocker::_lock_timeout),SOCKET_LOCKER_LOCK_TIME);
	return 0;
}

void SocketLocker::attach_state_changed_cb(Callback<void(int8_t)> func){
	_state_callback = func;
}

int8_t SocketLocker::get_state(){
	return _state;
}

void SocketLocker::_lock_timeout(){
	_motor.break_motor();
	if(_state == LOCKER_STATE_INITIATING){
		_state = LOCKER_STATE_UNLOCKED;
		return;
	}
	if(_state == LOCKER_STATE_UNLOCKING){
		if(_lock_det.read() == 1){	//succesfully unlocked
			_state = LOCKER_STATE_UNLOCKED;
		}else{
			_state = LOCKER_STATE_UNLOCK_FAIL;
		}
		if(_state_callback){ //call callback
			_state_callback.call(_state);
		}
	}else if(_state == LOCKER_STATE_LOCKING){
		if(_lock_det.read() == 0){	//succesfully locked
			_state = LOCKER_STATE_LOCKED;
		}else{
			_state = LOCKER_STATE_LOCK_FAIL;
		}
		if(_state_callback){ //call callback
			_state_callback.call(_state);
		}
	}
}

