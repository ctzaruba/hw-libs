/*
 * RollerManager.cpp
 *
 *  Created on: 13. 8. 2018
 *      Author: Viktor
 */


#ifndef ROLLERMANAGER_CPP_
#define ROLLERMANAGER_CPP_


#include "PinoutCLV.h"
#include "EM1300.h"
#include "EC310.h"
#include "RMController.h"
#include "EM1300.h"
#include "PosterManager.h"
#include "MotorsManager.h"








#define ROLLERDRIVE_CHANGER_PERIOD_MIN		((uint32_t) 5000)	// ms
#define ROLLERDRIVE_CHANGER_PERIOD_MAX		((uint32_t) 300000)	// ms
#define ROLLERDRIVE_CHANGER_PERIOD_DEFAULT	((uint32_t) 20000)	// ms


enum RollerError{
	ROLLER_NO_ERROR = 0,
	ROLLER_ERROR_IN_MANUAL = 1,
	ROLLER_ERROR_BARCODE_READER_INIT,
	ROLLER_ERROR_CALIBRATION_FAILED_RETRY,
	ROLLER_ERROR_CALIBRATION_FAILED_NO_RETRY,
	ROLLER_ERROR_NO_BARCODES,
	ROLLER_ERROR_NO_BOTTOM_STOP,
	ROLLER_ERROR_CHANGER_RANGE_OUT_OF_RANGE,
	ROLLER_ERROR_CHANGER_PERIOD_OVERFLOW,
	ROLLER_ERROR_CHANGER_PERIOD_UNDERFLOW,
	ROLLER_ERROR_START_CALIBRATION_FAILED,
	ROLLER_ERROR_MOTORS_NOT_CONTROLLED_BY_POSTERMANAGER,
	ROLLER_ERROR_EM1300_CONFIGURATION_TIMEOUT,
	ROLLER_ERROR_EM1300_WAITING_FOR_REPLY,
	ROLLER_ERROR_EM1300_SENDING_CONFIG,
	ROLLER_ERROR_EM1300_READER_NOT_EXIST,
	ROLLER_ERROR_EM1300_UNIMPLEMENTED_ERROR
};

/* testovani chyb
 *
 * ROLLER_ERROR_BARCODE_READER_INIT - odpojit čtečku před startem pripojením napajení
 * ROLLER_ERROR_CALIBRATION_FAILED_RETRY - zakrýt kod na jednom plakatu
 * ROLLER_ERROR_CALIBRATION_FAILED_NO_RETRY - nechat opakovat predchozi chybu
 * ROLLER_ERROR_NO_BARCODES - po uspesne klaibraci zakrýt čtečku
 * ROLLER_ERROR_NO_BOTTOM_STOP - najet co nejvýše, zakrýt čtečku a spustit kalibraci
 */

class RollerManager{


public:



#ifdef UNUSED_VARIABLES
	Timer radius_compensation;
	bool running_direction;
	bool running;
	float top_speed;
	const 	float dia_average = 65.0;			//60 mm
	const 	float dia_comp_coeff = 0.0011;	//1.9 mm/s = 0.0019 mm/ms
			float w2 = 40.0;					//bottom motor speed
	const	float w1 = 40.0;
			float d2 = 65.0;
			float d1 = 65.0;
	const 	float b = 0.0000274;
	int poster_cnt = 0;
#endif



	RollerManager(void);

	int get_poster_count(void);
	int get_poster_now(void);
	bool is_calibrated(void);

	// Set new period
	RollerError	set_changer_period(uint32_t period_ms);
	RollerError	set_changer_range(uint8_t start, uint8_t end);


	RollerError start_calibration(void);

	void attach_error_cb(Callback<void(RollerError)> func);

	/**
	 * Callback called when new poster should be displayed,
	 * that is motors start running and callback is called.
	 *
	 * @param int - number of the target poster
	 */
	void attach_poster_changing_cb(Callback<void(int)> func);

	/**
	 * Callback called whew new poster settings is finished,
	 * ie. called when motors stop.
	 *
	 * @param int - number of the reached poster
	 */
	void attach_poster_reached_cb(Callback<void(int)> func);


	RollerError get_barcode_state();

	RollerError get_internal_error();
	bool get_poster_changing();


protected:
	MotorsManager 	mm1;
	PosterManager 	pm;
	RMController 	*rm;
	EM1300 			*br;
	Timer 			br_timer;
	PwmOut 			*piezo;
	EventQueue 		evt;
	bool 			poster_changing;
	Thread 			_roller_thread;
	Callback<void(RollerError)> _error_cb;
	Callback<void(int)> _poster_changing_cb;
	Callback<void(int)> _poster_reached_cb;
	uint8_t			_cali_failed_cnt;

	uint32_t		_changer_period_ms;
	int				_changer_poster_start, _changer_poster_end, _changer_now;
	RollerError 	_internal_error;


	void _epic_error_occured(int err);
	void _poster_reached(int num);

	void print_logger_error();

	void poster_changer();


	void calibrate_wrap();


	void thread_function(void);



	void start_poster_change(int8_t poster_count);


	/**
	 * logic level on MCU goes from 1 to 0
	 */
	void button_pushed(uint8_t but);

	/**
	 * logic level on MCU goes from 1 to  0
	 */
	void button_released(uint8_t but);


	void piezo_stop();
	void new_bc();
	void new_bc_wrap();

	void mot_err_occ(bool occ);

	void calibration_failed();

	void _handle_error_event(RollerError err);

};

#endif /* ROLLERMANAGER_CPP_ */
