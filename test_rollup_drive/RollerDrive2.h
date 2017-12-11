/*
 * RollerDrive2.h
 *
 *  Created on: 7. 12. 2017
 *      Author: Viktor
 */

#ifndef ROLLERDRIVE2_H_
#define ROLLERDRIVE2_H_


#include "PCA9536.h"
#include "ByzanceLogger.h"
#include "byzance_debug.h"



#undef ROLLERDRIVE_DEBUGGING_LEVEL
#undef ROLLERDRIVE_DEBUGGING

#define ROLLERDRIVE_DEBUGGING 1

//#ifndef ROLLERDRIVE_DEBUGGING_LEVEL
#define ROLLERDRIVE_DEBUGGING_LEVEL		DEBUG_LEVEL_TRACE
//#endif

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

#define ROLLERDRIVE_BOTTOM_RELAY_RUN		((uint8_t) 3)
#define ROLLERDRIVE_BOTTOM_RELAY_DIR		((uint8_t) 2)

#define	ROLLERDRIVE_LIGHT_AVG				((uint8_t) 4)


#define	ROLLERDRIVE_LIGHT_NONE				((uint8_t) 0)
#define	ROLLERDRIVE_LIGHT_POSTER_MARK		((uint8_t) 1)	// Sensor on the poster mark.
#define	ROLLERDRIVE_LIGHT_POSTER_TOP		((uint8_t) 2)	// Sensor on top of the poster.
#define	ROLLERDRIVE_LIGHT_WHITE_PAPER_MARK	((uint8_t) 3)	// Edge of the top white paper mark.
#define	ROLLERDRIVE_LIGHT_POSTER_NEXT		((uint8_t) 4)	// Next poster.


#define SYSTEM_EVENT_RUN_UP					((uint32_t) 0b0000001)
#define SYSTEM_EVENT_STOP					((uint32_t) 0b0000010)
#define SYSTEM_EVENT_RUN_DOWN				((uint32_t) 0b0000100)
#define SYSTEM_EVENT_POSTER_MARK			((uint32_t) 0b0001000)
#define SYSTEM_EVENT_WHITE_PAPER_MARK		((uint32_t) 0b0010000)

#define SYSTEM_EVENT_POSTER_WAIT			((uint32_t) 0b0100000)



struct EdgeStruct {
    int 		time_between;
    bool 		level_this;
    bool 		level_last;
    Timer *		timer;
};

enum MotorState {RUN_UP, STOP, RUN_DOWN};
enum RollerMode {MODE_POSTER, MODE_CALIB, MODE_MAN};


class RollerDrive2{
	public:
		RollerDrive2(void);
		void set_event(uint32_t event);
		uint32_t get_state_now(void);
		uint32_t get_state_last(void);
		void set_poster(uint8_t dst);


	private:
		PCA9536 * 		_expander;
		Ticker *		_ticker;
		Thread *		_thread;
		//Timer *			_timer;


		uint8_t  		_run_up(void);
		uint8_t  		_run_down(void);
		uint8_t  		_stop(void);

		void 			_event_add(uint32_t event);
		void 			_event_remove(uint32_t event);
		bool 			_event_check(uint32_t event);

		uint8_t 		_motors_up(bool top = true, bool bottom = true);
		uint8_t 		_motors_down(bool top = true, bool bottom = true);
		uint8_t 		_motors_stop(void);

		void 			_sens_light_read(void);
		uint8_t			_proccess_time_edge(int32_t num);
		void			_thread_function(void);


		bool			_sens_light_array[ROLLERDRIVE_LIGHT_AVG];
		uint8_t			_sens_light_cntr;
		EdgeStruct 		_edge;
		MotorState		_state_now, _state_last;
		uint32_t		_event;
		RollerMode		_mode;

		uint8_t			_delay_cntr;

		uint8_t			_poster_cnt;
		uint8_t			_poster_dst;
		uint8_t			_poster_now;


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






#endif /* ROLLERDRIVE2_H_ */
