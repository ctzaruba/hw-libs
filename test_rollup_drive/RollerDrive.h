/*
 * RollerDrive.h
 *
 *  Created on: 10. 11. 2017
 *      Author: Viktor
 */

#ifndef ROLLERDRIVE_H_
#define ROLLERDRIVE_H_

#include "PCA9536.h"
#include "ByzanceLogger.h"
#include "byzance_debug.h"




#ifndef ROLLERDRIVE_DEBUGGING_LEVEL
#define ROLLERDRIVE_DEBUGGING_LEVEL		DEBUG_LEVEL_TRACE
#endif

#if ROLLERDRIVE_DEBUGGING
	#if ROLLERDRIVE_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define ROLLERDRIVE_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define ROLLERDRIVE_LOG(...);		{}
	#endif

	#if ROLLERDRIVE_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define ROLLERDRIVE_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define ROLLERDRIVE_ERROR(...);		{}
	#endif

	#if ROLLERDRIVE_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define ROLLERDRIVE_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define ROLLERDRIVE_WARNING(...);	{}
	#endif

	#if ROLLERDRIVE_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define ROLLERDRIVE_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define ROLLERDRIVE_INFO(...);	{}
	#endif

	#if ROLLERDRIVE_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define ROLLERDRIVE_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define ROLLERDRIVE_DEBUG(...);		{}
	#endif

	#if ROLLERDRIVE_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define ROLLERDRIVE_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define ROLLERDRIVE_TRACE(...);		{}
	#endif

#else
	#define ROLLERDRIVE_LOG(...);		{}
	#define ROLLERDRIVE_ERROR(...);		{}
	#define ROLLERDRIVE_WARNING(...);	{}
	#define ROLLERDRIVE_INFO(...);		{}
	#define ROLLERDRIVE_DEBUG(...);		{}
	#define ROLLERDRIVE_TRACE(...);		{}
#endif



#define ROLLERDRIVE_TOP_RELAY_RUN			((uint8_t) 0)
#define ROLLERDRIVE_TOP_RELAY_DIR			((uint8_t) 1)

#define ROLLERDRIVE_BOTTOM_RELAY_RUN			((uint8_t) 3)
#define ROLLERDRIVE_BOTTOM_RELAY_DIR			((uint8_t) 2)

#define	ROLLERDRIVE_LIGHT_AVG				((uint8_t) 4)


#define	ROLLERDRIVE_EVENT_NONE				((uint8_t) 0)
#define	ROLLERDRIVE_EVENT_POSTER_MARK		((uint8_t) 1)	// Sensor on the poster mark.
#define	ROLLERDRIVE_EVENT_POSTER_TOP			((uint8_t) 2)	// Sensor on top of the poster.
#define	ROLLERDRIVE_EVENT_WHITE_PAPER_MARK	((uint8_t) 3)	// Edge of the top white paper mark.
#define	ROLLERDRIVE_EVENT_POSTER_NEXT		((uint8_t) 4)	// Next poster.

#define ROLL_UP_AUTOMATIC_NONE			((uint8_t) 0)
#define ROLL_UP_AUTOMATIC_MODE_UP		((uint8_t) 1)
#define ROLL_UP_AUTOMATIC_MODE_DOWN		((uint8_t) 2)

class RollerDrive{
	public:
		RollerDrive(void);
		uint8_t 		set_poster(uint8_t num);
		uint8_t			enable_automatic_mode(void);
		uint8_t 		stop(void);
		void 			test_io(void);


	private:
		PCA9536 * 		_expander;
		Ticker *		_ticker;
		Thread *		_thread;
		Timer *			_timer;
		bool			_sens_light_mark;
		bool			_sens_light_mark_previos;
		bool			_sens_light_array[ROLLERDRIVE_LIGHT_AVG];
		uint8_t			_sens_light_cntr;

		int32_t 		_edge_time = 0;
		int32_t 		_edge_time_previos = 0;

		uint8_t			edge;
		uint8_t			edge_previous;
		int32_t 		_edge_event_time_previos = 0;

		bool			_change_dir;
		uint8_t			_poster_cnt;
		uint8_t			_poster_position;
		uint8_t			_calibration_paper_mark;
		bool			_automatic_ignore_white_mark;
		bool 			_calibration_ignore_white_mark;

		uint8_t			_calibration_mode;
		bool			_calibration_finished;

		uint8_t			_automatic_mode;
		uint8_t			_set_poster_mode;
		uint8_t			_set_poster_dst;	// Number of destination poster

		uint8_t 		_run_up(bool top, bool bottom);
		uint8_t 		_run_down(bool top, bool bottom);
		void 			_sens_light_read(void);
		uint8_t			_proccess_time_edge(int32_t num);
		void			_thread_function(void);
		uint8_t 		_stop_motors(void);

		void 			_calibration_mode_function(void);
		void 			_automatic_mode_function(void);
		void			_manual_mode_function(void);
		void			_set_poster_mode_function(void);

		void 			beep(uint8_t repeat, uint16_t period);

		DigitalIn * 	_rm_up;			// Pressed = 1, released = 0
		DigitalIn * 	_rm_down;		// Pressed = 1, released = 0
		DigitalIn * 	_rm_xxx;		// Pressed = 1, released = 0
		DigitalIn * 	_rm_onoff;		// On = 1, off = 0
		DigitalIn * 	_rm_connected;	// Remote connected = 1, disconnected = 0
		DigitalIn * 	_rm_automan;	// Auto = 1, man = 0

		DigitalIn * 	_sens_light;	// No reflected light received = 1, else 0

		PwmOut * 		_piezo;
		DigitalOut * 	ul3;
		DigitalOut * 	ul2;
		DigitalOut * 	ul1;
};

#endif /* ROLLERDRIVE_H_ */
