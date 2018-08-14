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

#include "EM1300.h"
#include "EC310.h"
#include "RMController.h"
#include "EM1300.h"
#include "PosterManager.h"
#include "MotorsManager.h"


#define RM_ONOFF 	Y19
#define RM_DOWN 	Y18
#define RM_UP 		Y17
#define RM_MAN 		Y16
#define RM_CONN 	Y15
#define RM_XX 		Y22




class RollerManager{



public:
	MotorsManager 	mm1;
	PosterManager 	pm;
	RMController 	*rm;
	EM1300 			*br;
	Timer 			br_timer;
	PwmOut 			*piezo;
	EventQueue 		evt;
	bool 			poster_changing;
	uint8_t 		poster_no;
	Thread 			_roller_thread;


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
		poster_changing = true;
		poster_no = 2;

		piezo = new PwmOut(Y26);
		piezo->write(0.5);
		piezo->period_us(336);

		br = new EM1300(Y10,Y09,115200);
		br->attach_new_barcode_cb(evt.event(this, &RollerManager::new_bc_wrap));

		rm = new RMController(RM_ONOFF, RM_DOWN, RM_UP, RM_MAN, RM_CONN, RM_XX);

		rm->attach_pushed(evt.event(this, &RollerManager::button_pushed));
		rm->attach_released(evt.event(this, &RollerManager::button_released));
		pm.attach_calibration_timeout_cb(evt.event(this, &RollerManager::calibration_failed));
		if(rm->get_state(RMControllerONOFF)){
			pm.lock_mm();
			pm.attach_calibration_done_cb(evt.event(this, &RollerManager::start_poster_change));
			evt.call_in(2000, this, &RollerManager::calibrate_wrap);
			poster_changing = true;
		}else{
			mm1.lock();
		}
		//mm1.lock();
		piezo->write(0);
		MotorsManager::attach_error_cb(evt.event(this, &RollerManager::mot_err_occ));
		//piezo.write(0);
		//mm1.lock();

		_roller_thread.set_priority(osPriorityBelowNormal);
		_roller_thread.start(callback(this, &RollerManager::thread_function));
	};

	void calibrate_wrap(){
		pm.calibrate();
	}


	void thread_function(void){
		while(1){
			br_timer.start();
			//to_computer("run vals %f %f\n",pm._time_to_run(2,1),pm._fx(1));
			evt.dispatch_forever();
		}
	}


	void poster_changer(){
		//static uint8_t poster_no = 2;
		static bool direction = 1;
		if(!poster_changing){
			return;
		}
		if(direction){
			int rc = pm.poster_up();
			if(rc == -2){
				pm.poster_down();
				direction = 0;
			}
		}else{
			int rc = pm.poster_down();
			if(rc == -2){
				pm.poster_up();
				direction = 1;
			}
		}
		evt.call_in(10000, this, &RollerManager::poster_changer);
	}

	void start_poster_change(){
		printf("cali done!!!\n\n");
		poster_changing = true;
		poster_no = 2;
		evt.call_in(10000, this, &RollerManager::poster_changer);
	}


	void button_pushed(uint8_t but){
		printf("released button %d\n",but);
		switch(but){
		case RMControllerONOFF:
			printf("using mm for mm1\n");
			pm.unlock_mm();
			mm1.lock();
			poster_changing = false;
		break;

		case RMControllerDOWN:
			printf("running motors down\n");
			if(!rm->get_state(RMControllerONOFF)){
				mm1.run_down(50.0);
			}else{
				pm.poster_down();
			}
		break;

		case RMControllerUP:
			if(!rm->get_state(RMControllerONOFF)){
				mm1.run_up(50.0);
			}else{
				pm.poster_up();
			}
			printf("running up\n");
		break;

		case RMControllerMAN:
		break;

		case RMControllerXX:
		break;
		default:
			printf("unknown button\n");
		}

	}

	void button_released(uint8_t but){
		printf("released button %d\n",but);
		switch(but){
		case RMControllerONOFF:
			printf("using mm for pm\n");
			mm1.unlock();
			pm.lock_mm();
			poster_changing = true;
			evt.call(this, &RollerManager::calibrate_wrap);
		break;

		case RMControllerDOWN:
		case RMControllerUP:
			if(!rm->get_state(RMControllerONOFF)){
				printf("stopping motors\n");
				mm1.stop();//evt.call(stop_motors_event);
			}

		break;

		case RMControllerMAN:
			mm1.emergency_stop();
		break;

		case RMControllerXX:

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
		if(rec != NULL && EM1300::ean8_checksum(rec)){
			pm.barcode_received_cb(rec);


			/*
			if(strcmp(rec->code,bot_stop_bc) == 0){
				if(mm1.is_running_up()){
					d2 = 59.0;
					mm1.stop();
				}
				printf("bot stop\n");
			}else if(strcmp(rec->code,top_stop_bc) == 0){
				if(mm1.is_running_down()){
					d1 = 59.0;
					mm1.stop();
				}
				printf("top stop\n");
			} else{
				if(calibration_phase == POSTERS_PHASE_1){
					if(time_from_last > 2000 && time_from_last < 5000){
						poster_cnt++;
						printf("found new poster %d\n",poster_cnt);
					}
				}*/
			br->delete_code(rec);
		}else{
			printf("invalid code\n");
		}
	}



	void new_bc_wrap(){
		//piezo->write(0.5);
		pm.start_bc_timer();
		//evt.call_in(100,piezo_stop);
		evt.call(this, &RollerManager::new_bc);
	}

	void mot_err_occ(bool occ){
		if(occ){
			printf("motor error occured\n");
		}else{
			printf("motor error released\n");
		}
	}

	void calibration_failed(){
		printf("Calibration failed, retry\n\n");
		evt.call_in(2000, this, &RollerManager::calibrate_wrap);
	}

};

#endif /* ROLLERMANAGER_CPP_ */
