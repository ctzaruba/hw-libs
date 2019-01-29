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

#define SOCKET_LOCKER_LOCK_TIME 0.3

class SocketLocker{
public:
	SocketLocker(PinName drv1, PinName drv2, PinName lock_det);

	int lock();

	int unlock();

	void attach_state_changed_cb(Callback<void(int8_t)> func);

	int8_t get_state();

protected:
	DigitalIn _lock_det;
	DRV8870 _motor;
	int8_t _state;
	Timeout _timeout;
	Callback<void(int8_t)> _state_callback;

	void _lock_timeout();
};


#endif /* SOCKETLOCKER_H_ */
