/*
 * RollerDrive.h
 *
 *  Created on: 10. 11. 2017
 *      Author: Viktor
 */

#ifndef ROLLERDRIVE_H_
#define ROLLERDRIVE_H_

#include "PCA9536.h"



#define ROLLUP_TOP_RELAY_RUN		((uint8_t) 0)
#define ROLLUP_TOP_RELAY_DIR		((uint8_t) 1)

#define ROLLUP_BOTTOM_RELAY_RUN		((uint8_t) 3)
#define ROLLUP_BOTTOM_RELAY_DIR		((uint8_t) 2)

#define	ROLLUP_LIGHT_AVG			((uint8_t) 4)

class RollerDrive{
	public:
		RollerDrive(void);
		uint8_t set_poster(uint8_t num);
		uint8_t find_first_poster(uint8_t num);
		uint8_t stop(void);


		uint8_t rm_run_up(bool top, bool bottom);
		uint8_t run_run_down(bool top, bool bottom);

		void sens_light_read(void);
		void test_io(void);

	private:
		PCA9536 * 		_expander;
		Ticker *		_ticker;
		Thread *		_thread;
		Timer *			_timer;
		bool			_sens_light_mark;
		bool			_sens_light_mark_previos;
		bool			_sens_light_array[ROLLUP_LIGHT_AVG];
		uint8_t			_sens_light_cntr;
		int32_t 		_edge_time = 0;
		int32_t 		_edge_time_previos = 0;


		bool			_find_poster;

		uint8_t 		run_up(bool top, bool bottom);
		uint8_t 		run_down(bool top, bool bottom);
		void			_thread_function(void);
		uint8_t			 _proccess_time_edge(int32_t num);


		DigitalIn * _rm_up;			// Pressed = 1, released = 0
		DigitalIn * _rm_down;		// Pressed = 1, released = 0
		DigitalIn * _rm_xxx;		// Pressed = 1, released = 0
		DigitalIn * _rm_onoff;		// On = 1, off = 0
		DigitalIn * _rm_connected;	// Remote connected = 1, disconnected = 0
		DigitalIn * _rm_automan;	// Auto = 1, man = 0

		DigitalIn * _sens_light;	// No reflected light received = 1, else 0

		PwmOut * _piezo;
		DigitalOut * ul3;
		DigitalOut * ul2;
		DigitalOut * ul1;
};

#endif /* ROLLERDRIVE_H_ */
