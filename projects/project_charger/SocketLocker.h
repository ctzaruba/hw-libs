/*
 * SockeLocker.h
 *
 *  Created on: 12. 11. 2018
 *      Author: martin
 */

#ifndef SOCKETLOCKER_H_
#define SOCKETLOCKER_H_

#include "mbed.h"
#include "DRV8870.h"
enum{
	LOCKER_STATE_UNLOCK_FAIL = -2,
	LOCKER_STATE_LOCK_FAIL = -1,
	LOCKER_STATE_LOCKED = 0,
	LOCKER_STATE_UNLOCKED,
	LOCKER_STATE_LOCKING,
	LOCKER_STATE_UNLOCKING,
	LOCKER_STATE_INITIATING
};

#define SOCKET_LOCKER_LOCK_TIME 0.6

class SocketLocker{
public:
	SocketLocker(PinName drv1, PinName drv2, PinName lock_det):_motor(drv1,drv2),_state_int(lock_det){
		/*if(_state_int.read()){
			_state = LOCKER_STATE_UNLOCKED;
		}else{
			_state = LOCKER_STATE_LOCKED;
		}*/


		//unlock
		_state = LOCKER_STATE_INITIATING;
		_motor.run_clockwise();
		_timeout.attach(callback(this,&SocketLocker::_lock_timeout),SOCKET_LOCKER_LOCK_TIME);

	}

	int lock(){
		if(_state ==  LOCKER_STATE_LOCKING || _state ==  LOCKER_STATE_UNLOCKING || _state ==  LOCKER_STATE_INITIATING){
			return -1;
		}
		if(_state ==  LOCKER_STATE_LOCKED){
			return -2;
		}
		/*if(_state_int.read() == 0){
			//already locked
			return -2;
		}*/
		_state = LOCKER_STATE_LOCKING;
		_motor.run_anticlockwise();
		_timeout.attach(callback(this,&SocketLocker::_lock_timeout),SOCKET_LOCKER_LOCK_TIME);
		_pulse_state = 0;
		return 0;
	}

	int unlock(){
		if(_state ==  LOCKER_STATE_LOCKING || _state ==  LOCKER_STATE_UNLOCKING || _state ==  LOCKER_STATE_INITIATING){
			return -1;
		}
		if(_state ==  LOCKER_STATE_UNLOCKED){
			return -2;
		}
		/*if(_state_int.read() == 1){
			//already unlocked
			return -2;
		}*/
		_state = LOCKER_STATE_UNLOCKING;
		_motor.run_clockwise();
		_timeout.attach(callback(this,&SocketLocker::_lock_timeout),SOCKET_LOCKER_LOCK_TIME);
		_pulse_state = 0;
		return 0;
	}

	void attach_state_changed_cb(Callback<void(int8_t)> func){
		_state_callback = func;
	}

	int8_t get_state(){
		return _state;
	}

protected:
	DRV8870 _motor;
	InterruptIn _state_int;
	int8_t _state;
	Timeout _timeout;
	Callback<void(int8_t)> _state_callback;
	uint8_t _pulse_state;

	void _locked(){
		//printf("l\n");
		if(_pulse_state == 1){
			_pulse_state = 2;
		}
		/*
		if(_state == LOCKER_STATE_LOCKING){
			_motor.disable();
			_state = LOCKER_STATE_LOCKED;
			_timeout.detach();
			if(_state_callback){ //call callback
				_state_callback.call(_state);
			}
		}*/
	}

	void _unlocked(){
		//printf("u\n");
		if(_pulse_state == 0){
			_pulse_state = 1;
		}
		/*
		if(_state == LOCKER_STATE_UNLOCKING){
			_motor.disable();
			_state = LOCKER_STATE_UNLOCKED;
			_timeout.detach();
			if(_state_callback){ //call callback
				_state_callback.call(_state);
			}
		}*/

	}

	void _lock_timeout(){
		_motor.disable();
		if(_state == LOCKER_STATE_INITIATING){
			_state = LOCKER_STATE_UNLOCKED;
			_state_int.rise(callback(this,&SocketLocker::_locked));
			_state_int.fall(callback(this,&SocketLocker::_unlocked));
			return;
		}
		//printf("ps %d\n",_pulse_state);
		if(_state == LOCKER_STATE_UNLOCKING){
			if(_pulse_state == 2){	//succesfully locked
				_state = LOCKER_STATE_UNLOCKED;
			}else{
				_state = LOCKER_STATE_UNLOCK_FAIL;
			}
			if(_state_callback){ //call callback
				_state_callback.call(_state);
			}
		}else if(_state == LOCKER_STATE_LOCKING){
			if(_pulse_state == 2){	//succesfully locked
				_state = LOCKER_STATE_LOCKED;
			}else{
				_state = LOCKER_STATE_LOCK_FAIL;
			}
			if(_state_callback){ //call callback
				_state_callback.call(_state);
			}
		}
	}
};


#endif /* SOCKETLOCKER_H_ */
