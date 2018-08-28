/*
 * MotorsManager.h
 *
 *  Created on: 23. 7. 2018
 *      Author: martin
 */

#ifndef MOTORSMANAGER_H_
#define MOTORSMANAGER_H_

#include "EC310.h"

#define MCU_M_PWM_1 Y06
#define MCU_M_DIR_1 Y03
#define MCU_M_PWR_1 Y04
#define MCU_M_ERR_1 Y05

#define MCU_M_PWM_2 Y08
#define MCU_M_DIR_2 Y12
#define MCU_M_PWR_2 Y13
#define MCU_M_ERR_2 Y14

enum{
	MM_MotorsStopped = 0,
	MM_MottorsRunning,
	MM_MotorsStopping
};

class MotorsManager{
public:

	MotorsManager()//:_lock(1)
	{
		if(!_initiased){
			_owner = NULL;
			_initiased = true;
			_motor_bot = new EC310(MCU_M_PWM_1, MCU_M_DIR_1, MCU_M_PWR_1, MCU_M_ERR_1);
			_motor_top = new EC310(MCU_M_PWM_2, MCU_M_DIR_2, MCU_M_PWR_2, MCU_M_ERR_2);
			_motor_bot->attach_error_callback(&MotorsManager::_motor_error_cb);
			_motor_top->attach_error_callback(&MotorsManager::_motor_error_cb);
			_running_direction = false;
			_running = false;
		}
	}

	void run_up(float speed=40.0);

	void run_down(float speed=40.0, bool periodical_break = false);

	void stop(float overlap = 0.4,Callback<void(void)> done_cb = NULL );

	void emergency_stop();

	bool is_running();

	bool is_running_up();

	bool is_running_down();

	void power_off();

	void power_on();

	int32_t lock(uint32_t millisec=osWaitForever);

	int unlock();

	bool is_controlled();

	static void attach_error_cb(Callback<void(bool)> func);

protected:
	//static Semaphore _lock;		//
	static Timeout _stop_timeout;
	static Timeout _gravity_compensation_timeout;
	static bool _running_direction;
	static uint8_t _running;
	static EC310 *_motor_bot;
	static EC310 *_motor_top;
	static MotorsManager *_owner;
	static bool _initiased;
	Callback<void(void)> _stop_done_cb;
	//void(* _stop_done_cb)(void) ;
	void _gravity_cancel();
	void _motor_bot_stop_wrap();
	void _motor_top_stop_wrap();
	void _motor_bot_power_on_wrap();
	void _motor_top_power_on_wrap();
	static void _motor_error_cb(bool occ_nrel);

	static Callback<void(bool)> _err_cb;
	static bool _error_state;
};



#endif /* MOTORSMANAGER_H_ */
