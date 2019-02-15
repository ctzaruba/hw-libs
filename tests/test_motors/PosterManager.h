/*
 * PosterManager.h
 *
 *  Created on: 23. 7. 2018
 *      Author: martin
 */

#ifndef POSTERMANAGER_H_
#define POSTERMANAGER_H_

#include "MotorsManager.h"
#include "EM1300.h"



#define POSTER_MAX_CNT 10

#define POSTER_CALIBRATED_RATIO 	((float)20.0)
#define POSTER_ACTUAL_RATIO 		((float)36.0)
#define POSTER_RATIO 				((float)(POSTER_ACTUAL_RATIO/POSTER_CALIBRATED_RATIO))
#define POSTER_CALI_TIMEOUT 		((float)3.3*POSTER_RATIO)

enum{
	POSTERS_NOT_REQ = 0,
	POSTERS_REQ,				//i dont know anything
	POSTERS_PHASE_1,			//finding top stop
	POSTERS_PHASE_2,			//finding bot stop
	POSTERS_PHASE_3,			//rolling to last poster
	POSTERS_CALIBRATION_DONE	//calibration done
};

enum PosterManagerError{
	POSTER_NO_ERROR,
	POSTER_EPIC_ERROR_CALI_BARCODE_TIMEOUT = 1,	//barcode timeout in calibration phase 1
	POSTER_EPIC_ERROR_NO_BARCODE,				//expected barcode not received multiple times
	POSTER_EPIC_MOTORS_NOT_CONTROLLED_BY_POSTERMANAGER,
	POSTER_EPIC_STOP_WITHOUT_BARCODE
};


const float tab[5][5]= \
		{{ 0.0,	3600.0,	6970.0,	10140.0,	13100.0},
		{ 3000.0,	0.0,	3450.0,	6550.0,	9510.0},
		{ 6130.0,	3175.0,	0.0,	3300.0,	6130.0},
		{ 9510.0,	6550.0,	3350.0,	0.0,	3150.0},
		{ 13100.0,	10140.0,	6970.0,	3525.0,	0.0}};


class PosterManager{
public:

	/**
	 * Constructor.
	 */
	PosterManager(){
		_calibration_phase = POSTERS_NOT_REQ;
		_poster_cnt = 0;
		_setting_in_progress = false;
		_rolls_without_bc = 0;
		//_calibrated = false;
	}

	void start_bc_timer();

	/**
	 * Attach callback that is called when calibration is done.
	 *
	 * @param func function to be called
	 */
	void attach_calibration_done_cb(Callback<void(int8_t)> func);

	/**
	 * Attach callback that is called on calibration timeout (barcode not recevied in expected time).
	 *
	 * @param func function to be called
	 */
	void attach_calibration_timeout_cb(Callback<void(void)> func);

	/**
	 * Attach callback that is called when epic error occured.
	 *
	 * @param func function to be called
	 */
	void attach_epic_error_cb(Callback<void(int)> func);

	/**
	 * This function should be called by upper layer when new barcode is received.
	 *
	 * @param rec pointer to received barcode
	 */
	void barcode_received_cb(barcode_t* rec);

	void attach_poster_reached_cb(Callback<void(int)> func);

	/**
	 * Set poster.
	 *
	 * @param post poster to be set
	 * @return 0 on success, -1 when calibration is not done, -2 when poster does not exist, -3 when running, -4 when poster already set, -5 when setting already in progress
	 */
	int set_poster(uint8_t post);

	int poster_up();

	int poster_down();

	int get_poster_count();

	int get_poster_actual();


	/**
	 * Lock motors manager to be used by poster manager.
	 *
	 * @return  0 on success, -1 when other instance is holding motors manager
	 */
	int lock_mm();

	/**
	 * Unlock motors manager.
	 *
	 * @return 0 on success, -1 when other instance is holding motors manager
	 */
	int unlock_mm();

	/**
	 * Run calibration proccess.
	 */
	PosterManagerError calibrate();

	bool is_calibrated(void);

	//diagonal function for direction up
	float _fx(uint8_t k);

	//diagonal function for direction down
	float _fx2(uint8_t k);

	/**
	 * Vypocet matice. Sčítání z plakátu na plakát (tj. 6 > 1 sečte 6 > 5 + 5 > 4 + ... + 2 > 1)
	 */
	float _time_to_run(uint8_t ii, uint8_t jj);



protected:
	MotorsManager _mm;
	uint8_t 	_poster_cnt;
	uint8_t 	_calibration_phase;
	Timer		_last_poster;
	Timeout 	_stop_timeout;
	uint8_t 	_actual_poster;
	Timer 		_last_bc_timer;
	Timer 		_run_time;
	bool 		_setting_in_progress;
	Callback<void(int)> _poster_reached_cb;

	/**
	 * Function to be called on when delayed stop required. ISR context.
	 */
	void _stop_wrapper();

	/*
	 * Callback to be called when stop is done. ISR context.
	 */
	void _stop_done(void);

	/*
	 * Callback to be called when calibration is done. ISR context.
	 */
	void _stopped_after_cali();

	barcode_t* _get_poster_bc(uint8_t i);

	/*
	 * Callback to be called when calibration timeout. ISR context.
	 */
	void _cali_to();

	Callback<void(int8_t)> _cali_done_cb;
	Callback<void(void)> _cali_timeout_cb;
	Callback<void(int)> _epic_error_cb;


	barcode_t _poster_bc[10];

	Timeout _calibration_timeout;
	float _speed[POSTER_MAX_CNT];
	float _dtd[POSTER_MAX_CNT];
	float _dtu[POSTER_MAX_CNT];

	uint32_t _rolls_without_bc;
};



#endif /* POSTERMANAGER_H_ */
