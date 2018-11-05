/*
 * RollerManager.cpp
 *
 *  Created on: 13. 8. 2018
 *      Author: Viktor
 */


#ifndef ROLLERMANAGER_CPP_
#define ROLLERMANAGER_CPP_

#include "mbed.h"
#include "byzance.h"

#include "PinoutCLV.h"
#include "EM1300.h"
#include "EC310.h"
#include "RMController.h"
#include "EM1300.h"
#include "PosterManager.h"
#include "MotorsManager.h"
#include "InterruptLogger.h"




#define ROLLERDRIVE_CHANGER_PERIOD_MIN		((uint32_t) 5000)	// ms
#define ROLLERDRIVE_CHANGER_PERIOD_MAX		((uint32_t) 120000)	// ms
#define ROLLERDRIVE_CHANGER_PERIOD_DEFAULT	((uint32_t) 10000)	// ms

enum{
	ROLLER_NO_ERROR = 0,
	ROLLER_ERROR_BARCODE_READER_INIT = 1,
	ROLLER_ERROR_CALIBRATION_FAILED_RETRY,
	ROLLER_ERROR_CALIBRATION_FAILED_NO_RETRY,
	ROLLER_ERROR_NO_BARCODES,
	ROLLER_ERROR_NO_BOTTOM_STOP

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



	RollerManager(void){

		//piezo.write(0);
		//mm1.lock();
		_internal_error = ROLLER_NO_ERROR;
		_cali_failed_cnt = 0;
		_roller_thread.set_priority(osPriorityNormal);
		_roller_thread.start(callback(this, &RollerManager::thread_function));
	};

	int get_poster_count(void){
		return pm.get_poster_count();
	}

	int get_poster_now(void){
		return pm.get_poster_actual();
		// return _changer_now;
	}
	bool is_calibrated(void){
		return pm.is_calibrated();
	}

	// Set new period
	int	set_changer_period(uint32_t period_ms){
		printf("call set_changer_period(%d)\n", period_ms);
		if(period_ms < ROLLERDRIVE_CHANGER_PERIOD_MIN){
			printf("correcting period (underflow)\n");
			_changer_period_ms = ROLLERDRIVE_CHANGER_PERIOD_MIN;
			return 1;
		} else {
			if(period_ms > ROLLERDRIVE_CHANGER_PERIOD_MAX){
				printf("correcting period (overflow)\n");
				_changer_period_ms = ROLLERDRIVE_CHANGER_PERIOD_MAX;
				return 2;
			}
		}
		_changer_period_ms = period_ms;

		return 0;
	}

	int	set_changer_range(uint8_t start, uint8_t end){
		printf("call set_changer_range(%d, %d), cnt=%d\n", start, end, pm.get_poster_count());

		if((start > end) || (start == 0) || (end > pm.get_poster_count())){
			return 1;
		}

		_changer_poster_start = start;
		_changer_poster_end = end;
		return 0;
	}


	int start_calibration(void){
		return pm.calibrate();
	}

	void attach_error_cb(Callback<void(int)> func){
		_error_cb = callback(func);
	}

	int get_barcode_state(){
		if(br){
			return br->get_state();
		}
		return -1;	//barcode reader does not exist
	}

	int get_internal_error(){
		return _internal_error;
	}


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
	Callback<void(int)> _error_cb;
	uint8_t			_cali_failed_cnt;

	uint32_t		_changer_period_ms;
	int				_changer_poster_start, _changer_poster_end, _changer_now;
	int _internal_error;


	void _epic_error_occured(int err){
		pm.unlock_mm();
		printf("epic error (%d) occured on poster manager, unlocking\n",err);
		switch(err){
		case POSTER_EPIC_ERROR_CALI_BARCODE_TIMEOUT:
			_handle_error_event(ROLLER_ERROR_NO_BOTTOM_STOP);
			break;
		case POSTER_EPIC_ERROR_NO_BARCODE:
			_handle_error_event(ROLLER_ERROR_NO_BARCODES);
			break;
		default:
			printf("unknown error %d\n",err);
		}
	}

	void print_logger_error(){
		printf("logger errors: %d\n",InterruptLogger::get_alloc_error());
	}

	void poster_changer(){
		static bool direction = 1;
		if(!poster_changing){
			return;
		}

		_changer_now = pm.get_poster_actual();
		printf("changer dir = %d, get_poster_actual=%d\n", direction, _changer_now);

		if(_changer_now < 0){
			printf("changer chyba: %d\n\n", _changer_now);
			return;
		}


		// Reached top poster position?
		if(_changer_now >= _changer_poster_end){
			direction = 0;	// Reverse direction
		}
		// Reached bottom poster position?
		if(_changer_now <= _changer_poster_start){
			direction = 1;	// Reverse direction
		}

		// If only range is only one poster and roller has already reached this poster, don't change poster position
		if(!((_changer_poster_end == _changer_poster_start) &&  (_changer_poster_start == _changer_now))){
			// Poster up or down
			if(direction){
				int rc = pm.poster_up();
				if(rc == 0){
					_changer_now++;
				}else{
					printf("Changer UP error rc=%d\n", rc);
				}
			}else{
				int rc = pm.poster_down();
				if(rc == 0){
					_changer_now--;
				}else{
					printf("Changer DOWN error rc=%d\n", rc);
				}
			}
		}
		evt.call_in(_changer_period_ms, this, &RollerManager::poster_changer);
	}


	void calibrate_wrap(){
		pm.calibrate();
	}


	void thread_function(void){

		poster_changing = true;

		//interrupt logger
		InterruptLogger::init(&evt);

		//init piezo
		piezo = new PwmOut(CLV_PIEZO_PIN);
		piezo->write(0.0);
		piezo->period_us(336);

		piezo->write(0.5);
		Thread::wait(250);
		piezo->write(0.0);
		Thread::wait(250);
		piezo->write(0.5);
		Thread::wait(250);
		piezo->write(0.0);


		//init and handle barcode reader
		br = new EM1300(CLV_EM1300_PIN_TX,CLV_EM1300_PIN_RX);
		if(br->get_state()){
			_handle_error_event(ROLLER_ERROR_BARCODE_READER_INIT);
			printf("barcode reader init error %d\n",br->get_state());
		}
		br->attach_new_barcode_cb(evt.event(this, &RollerManager::new_bc_wrap));


		// Poster manager
		pm.attach_calibration_timeout_cb(evt.event(this, &RollerManager::calibration_failed));
		pm.attach_calibration_done_cb(evt.event(this, &RollerManager::start_poster_change));
		pm.attach_epic_error_cb(evt.event(callback(this,&RollerManager::_epic_error_occured)));

		//init and handle remote controller after power on
		rm = new RMController(CLV_RM_ONOFF, CLV_RM_DOWN, CLV_RM_UP, CLV_RM_MAN, CLV_RM_CONN, CLV_RM_XX);
		rm->attach_pushed(evt.event(this, &RollerManager::button_pushed));
		rm->attach_released(evt.event(this, &RollerManager::button_released));
		if(rm->get_state(RMControllerMAN) && br->get_state() == EM1300_CONFIGURED){
			pm.lock_mm();
			evt.call_in(2000, this, &RollerManager::calibrate_wrap);
			poster_changing = true;
		}else{
			mm1.lock();
			if(rm->get_state(RMControllerONOFF) && rm->is_connected()){
				mm1.power_off();
			}
		}

		piezo->write(0);

		//attach error callback for motors
		MotorsManager::attach_error_cb(evt.event(this, &RollerManager::mot_err_occ));

		//print logger errors every 5 s
		evt.call_every(5000,callback(this,&RollerManager::print_logger_error));

		while(1){
			br_timer.start();
			evt.dispatch_forever();
		}
	}



	void start_poster_change(int8_t poster_count){
		_internal_error = ROLLER_NO_ERROR;
		_cali_failed_cnt = 0;
		printf("Calibration done!!! (poster count=%d)\n\n", poster_count);
		poster_changing = true;

		// Define default values for poster changing
		_changer_period_ms = ROLLERDRIVE_CHANGER_PERIOD_DEFAULT;
		_changer_now = pm.get_poster_actual();
		_changer_poster_start = 1;
		_changer_poster_end = pm.get_poster_count();
		evt.call_in(10000, this, &RollerManager::poster_changer);

		printf("Poster changer start with T=%dms, range <%d, %d>, actual poster %d\n", _changer_period_ms, _changer_poster_start, _changer_poster_end, _changer_now);
	}


	void button_pushed(uint8_t but){
		printf("released button %d\n",but);
		switch(but){
		case RMControllerONOFF:
			printf("powering off motors\n");
			mm1.power_on();
		break;

		case RMControllerDOWN:
			printf("running motors down\n");
			if(!rm->get_state(RMControllerMAN)){
				if(!rm->get_state(RMControllerONOFF)){
					mm1.run_down(50.0);
				}
			}else{
				pm.poster_down();
			}
		break;

		case RMControllerUP:
			if(!rm->get_state(RMControllerMAN)){
				if(!rm->get_state(RMControllerONOFF)){
					mm1.run_up(50.0);
				}
			}else{
				pm.poster_up();
			}
			printf("running up\n");
		break;

		case RMControllerMAN:
			printf("using motors for manual control\n");
			pm.unlock_mm();
			mm1.lock();
			poster_changing = false;
		break;

		case RMControllerXX:
			printf("emergency stopping\n");
			mm1.emergency_stop();
		break;

		default:
			printf("unknown button\n");
		}

	}

	void button_released(uint8_t but){
		printf("released button %d\n",but);
		switch(but){
		case RMControllerONOFF:
			printf("powering on motors\n");
			mm1.power_off();

		break;

		case RMControllerDOWN:
		case RMControllerUP:
			if(!rm->get_state(RMControllerMAN)){
				printf("stopping motors\n");
				mm1.stop();//evt.call(stop_motors_event);
			}
		break;

		case RMControllerMAN:
			printf("using motors for posters\n");
			mm1.unlock();
			if(br->get_state() == EM1300_CONFIGURED){
				pm.lock_mm();
				poster_changing = true;
				evt.call(this, &RollerManager::calibrate_wrap);
			}else{
				printf("cant lock poster manager - barcode reader not properly initiated\n");
			}

		break;

		case RMControllerXX:
			printf("already emergency stopped\n");
		break;

		default:
			printf("unknown button\n");
		}

	}


	void piezo_stop(){
		piezo->write(0.0);
	}

	void new_bc(){
		br_timer.stop();
		int time_from_last = br_timer.read_ms();
		printf("new barcode in %d ms\n",time_from_last);
		br_timer.reset();
		br_timer.start();
		barcode_t* rec = br->get_next();
		static barcode_t last;
		if(*rec == last){

		}else{
			piezo->write(0.5);
			evt.call_in(100, this, &RollerManager::piezo_stop);
		}
		memcpy(&last,rec,sizeof(last));
		printf("bc ptr %p len %d: ",rec, rec->len);
		for(uint8_t i = 0; i < rec->len; i++){
			printf("%c",rec->code[i]);
		}
		printf("\n");
		if(rec != NULL){
			if(EM1300::ean8_checksum(rec)){
				pm.barcode_received_cb(rec);
			}else{
				printf("invalid code\n");
			}
			br->delete_code(rec);
		}
	}



	void new_bc_wrap(){
		pm.start_bc_timer();
		evt.call(this, &RollerManager::new_bc);
	}

	void mot_err_occ(bool occ){
		if(occ){
			printf("motor error occured\n\n");
		}else{
			printf("motor error released\n\n");
		}
	}

	void calibration_failed(){
		if(_cali_failed_cnt < 3){
			_cali_failed_cnt++;
			Console::warn("Calibration failed, retry\n");
			printf("Calibration failed, retry\n");
			evt.call_in(2000, this, &RollerManager::calibrate_wrap);
			_handle_error_event(ROLLER_ERROR_CALIBRATION_FAILED_RETRY);
		}else{
			Console::error("Calibration failed too many times.\n");
			printf("Calibration failed too many times.\n");
			pm.unlock_mm();
			_handle_error_event(ROLLER_ERROR_CALIBRATION_FAILED_NO_RETRY);
		}
	}

	void _handle_error_event(int err){
		switch(err){
		case ROLLER_ERROR_BARCODE_READER_INIT:
			//switch internal status
			_internal_error = ROLLER_ERROR_BARCODE_READER_INIT;
		break;
		case ROLLER_ERROR_CALIBRATION_FAILED_RETRY:
			//do nothing
		break;
		case ROLLER_ERROR_CALIBRATION_FAILED_NO_RETRY:
			//switch internal status
			_internal_error = ROLLER_ERROR_CALIBRATION_FAILED_NO_RETRY;
		break;
		case ROLLER_ERROR_NO_BARCODES:
			_internal_error = ROLLER_ERROR_NO_BARCODES;
			//switch internal status
		break;
		case ROLLER_ERROR_NO_BOTTOM_STOP:
			_internal_error = ROLLER_ERROR_NO_BOTTOM_STOP;
			//switch internal status
		break;
		}
		if(_error_cb){
			_error_cb.call(err);
		}

	}

};

#endif /* ROLLERMANAGER_CPP_ */
