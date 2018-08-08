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

enum{
	POSTERS_NOT_REQ = 0,
	POSTERS_REQ,			//i dont know anything
	POSTERS_PHASE_1,			//finding top stop
	POSTERS_PHASE_2,			//finding bot stop
	POSTERS_PHASE_3,			//rolling to last poster
	POSTERS_CALIBRATION_DONE	//calibration done
};

char bot_stop_bc[] = "0000107\0";
char top_stop_bc[] = "0000093\0";

const float tab[5][5]= \
		{{ 0.0,	3600.0,	6970.0,	10140.0,	13100.0},
		{ 3000.0,	0.0,	3450.0,	6550.0,	9510.0},
		{ 6130.0,	3175.0,	0.0,	3300.0,	6130.0},
		{ 9510.0,	6550.0,	3350.0,	0.0,	3150.0},
		{ 13100.0,	10140.0,	6970.0,	3525.0,	0.0}};


class PosterManager{
public:

	PosterManager(){
		_calibration_phase = POSTERS_NOT_REQ;
		_poster_cnt = 0;
		_setting_in_progress = false;
		//_calibrated = false;
	}

	void start_bc_timer(){
		_last_bc_timer.reset();
		_last_bc_timer.start();
	}

	void attach_calibration_done_cb(Callback<void(void)> func){
		_cali_done_cb = callback(func);
	}

	void barcode_received_cb(barcode_t* rec){
		/*if(!_mm.is_controlled()){
			printf("poster manager dont own motors\n");
			return;
		}*/

		if(strcmp(rec->code,top_stop_bc) == 0){	//stop when barcode is
			if(_calibration_phase == POSTERS_PHASE_2){
				_calibration_phase = POSTERS_PHASE_3;
				printf("running phase 3\n");
				_mm.stop(2.5, callback(this,&PosterManager::_stop_done) );
				for(uint8_t i = 1; i <= _poster_cnt; i++){
					char temp[64];
					barcode_t *p = _get_poster_bc(i);
					EM1300::print_bc(temp,p);
					printf("poter %d bc %s\n",i,temp);
				}
				//printf("stoping for 2 seconds\n");
				//Thread::wait(2300);
			}else if(_mm.is_running_down()){
				_mm.stop();
			}
			printf("bot stop\n");
		}else if(strcmp(rec->code,bot_stop_bc) == 0){
			if(_calibration_phase == POSTERS_PHASE_1){
				_calibration_phase = POSTERS_PHASE_2;
				_mm.stop( 0.4, callback(this,&PosterManager::_stop_done)  );
				printf("running phase 2\n");
			}else if(_mm.is_running_up()){
				_mm.stop();
			}
			_last_poster.reset();
			_last_poster.start();
			printf("top stop\n");
		}else{
			//calibration running
			if(_calibration_phase == POSTERS_PHASE_2){
				_last_poster.stop();
				int lp = _last_poster.read_ms();
				_last_poster.reset();
				_last_poster.start();
				if(_poster_cnt == 0){
					_poster_bc[_poster_cnt] = *rec;
					_poster_cnt++;
				}else{
					if(lp < 1000){
						printf("too short, probably the same poster\n");
					}else if(lp > 4000){
						printf("too long, prob skipped poster\n");
					}else{
						_poster_bc[_poster_cnt] = *rec;
						_poster_cnt++;
						printf("found poster no  %d after %d\n",_poster_cnt,lp);
					}
				}
			}
			/*if(_calibration_phase == POSTERS_PHASE_3){
				printf("phase 3 attach\n");
				_stop_timeout.attach(callback(this,&PosterManager::_stop_wrapper),0.5250);
			}*/
			//calibration is done
			if(_calibration_phase == POSTERS_CALIBRATION_DONE){
				if(_mm.is_running_up()){
					//todo: odhadnout pole a poresit indexy (aktualni poster 2...4??
					const float dt[] = {1.1,1.05, 1.0, 0.95, 1.1, 1.0};
					if(_actual_poster > 1){
						barcode_t *p = _get_poster_bc(_actual_poster-1);
						char temp[64];
						EM1300::print_bc(temp,p);
						printf("desired bc %s ",temp);
						EM1300::print_bc(temp,rec);
						printf("found %s ",temp);
						if(*p == *rec){
							printf("attaching %f for poster %d up\n",dt[_actual_poster-2],_actual_poster);
							_stop_timeout.attach( callback(this,&PosterManager::_stop_wrapper), dt[_actual_poster-2]);
						}else{
							printf("\n");
						}
					}else{
						printf("asi prejeto\n");
					}

				}else if(_mm.is_running_down()){
					const float dt[] = {1.5,1.30, 1.35, 1.45, 1.1, 1.0};
					barcode_t *p = _get_poster_bc(_actual_poster );
					char temp[64];
					EM1300::print_bc(temp,p);
					printf("desired bc %s ",temp);
					EM1300::print_bc(temp,rec);
					printf("found %s ",temp);
					if(*p == *rec){
						printf("attaching %f for poster %d down\n",dt[_actual_poster-1],_actual_poster);
						_stop_timeout.attach( callback(this,&PosterManager::_stop_wrapper), dt[_actual_poster-1]);
					}else{
						printf("\n");
					}
				}else{
					//found barcode when stopped
				}
			}
		}
	}

	int set_poster(uint8_t post){
		printf("set poster %d called\n",post);
		if(_calibration_phase != POSTERS_CALIBRATION_DONE){
			printf("calibration not done\n");
			return -1;
		}
		if(post > _poster_cnt || post == 0){
			printf("requesting nonexisting poster %d of %d\n",post,_poster_cnt);
			return -2;
		}
		if(_mm.is_running()){
			printf("we are running now\n");
			return -3;
		}
		if(_actual_poster == post){
			printf("requested poster already set\n");
			return -4;
		}
		if(_setting_in_progress){
			printf("already in progess\n");
			return -5;
		}
		_setting_in_progress = true;
		int difference =  post - _actual_poster;
		float time_run = _time_to_run(_actual_poster,post);
		printf("from %d to %d (max %d) is time %f\n",_actual_poster,post,_poster_cnt,time_run);
		_actual_poster = post;

		if(difference > 0){
			printf("running %d posters up\n",difference);
			_mm.run_up(50.0);
		}else{
			printf("running %d posters up\n",difference);
			_mm.run_down(50.0);
		}
		_stop_timeout.attach( callback(this,&PosterManager::_stop_wrapper), time_run/1000.0 );
		return 0;
	}

	int poster_up(){
		return set_poster(_actual_poster+1);
	}

	int poster_down(){
		return set_poster(_actual_poster-1);
	}

	int lock_mm(){
		return _mm.lock();
	}

	void unlock_mm(){
		_calibration_phase = POSTERS_NOT_REQ;
		_mm.unlock();
		return;
	}

	void calibrate(){
		//check cal status first
		printf("calibrating\n");
		_poster_cnt = 0;
		_mm.run_up(50.0);	//try to find bot stop
		_calibration_phase = POSTERS_PHASE_1;
	}

	float _fx(uint8_t k){
	    return 2700.0-150.0*(k-1);//3800.0 - 210.0*((float)k-1.0);//31.0*k*k-401.8*k+4022;//
	}

	float _fx2(uint8_t k){
		return 2850.0-175.0*(k-1);//3800.0 - 210.0*((float)k-1.0);//31.0*k*k-401.8*k+4022;//
	}

	float _time_to_run(uint8_t ii, uint8_t jj){  //i sloupec j radek
		//return tab[ii-1][jj-1];
	    float sum = 0.0;

	    if(ii == jj){
	        return 0.0;
	    }
	    if(ii < jj){
	        for(uint8_t i = ii; i < jj; i++){
	        	sum+=_fx(i);
	        }
	    }else{
	        ii = _poster_cnt+1-ii;
	        jj = _poster_cnt+1-jj;
	        for(uint8_t i =  ii; i < jj; i++){
	        	sum+=_fx2(i);
	        }
	    }
	    return sum;
	}

protected:
	MotorsManager _mm;
	uint8_t 	_poster_cnt;
	//bool 		_calibrated;
	uint8_t 	_calibration_phase;
	Timer		_last_poster;
	Timeout 	_stop_timeout;
	uint8_t 	_actual_poster;
	Timer 		_last_bc_timer;
	bool 		_setting_in_progress;

	void _stop_wrapper(){
		if(_calibration_phase == POSTERS_PHASE_3){

			_actual_poster = 1;
			_setting_in_progress = false;
			_mm.stop(0.2,callback(this,&PosterManager::_stopped_after_cali));
			/**/
			return;
			printf("calibration done\n");
		}
		_last_bc_timer.stop();
		printf("stopping after %d ms on %d\n",_last_bc_timer.read_ms(),_actual_poster);
		if(_mm.is_running_down()){
			_mm.stop(0.2,callback(this,&PosterManager::_stop_done));
			printf("running down\n");
		}else{
			_mm.stop(0.1,callback(this,&PosterManager::_stop_done));
		}
	};

	void _stop_done(void){
		printf("stop done called\n");
		if(_calibration_phase == POSTERS_PHASE_2){
			_mm.run_down(50.0,true);
			return;
		}
		if(_calibration_phase == POSTERS_PHASE_3){
			_mm.run_up();
			_stop_timeout.attach(callback(this,&PosterManager::_stop_wrapper),0.001);
			return;
		}
		if(_setting_in_progress){
			_setting_in_progress = false;
			return;
		}
	}

	void _stopped_after_cali(){
		_calibration_phase = POSTERS_CALIBRATION_DONE;
		if(_cali_done_cb){
			_cali_done_cb.call();
		}
	}

	barcode_t* _get_poster_bc(uint8_t i){	//poster 1..._poster_cnt
		if(i > _poster_cnt){
			return NULL;
		}
		return &_poster_bc[_poster_cnt-i];
	}

	Callback<void(void)> _cali_done_cb;

	barcode_t _poster_bc[10];




};



#endif /* POSTERMANAGER_H_ */
