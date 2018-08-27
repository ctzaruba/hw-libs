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
#define POSTER_CALI_TIMEOUT 3.0
enum{
	POSTERS_NOT_REQ = 0,
	POSTERS_REQ,				//i dont know anything
	POSTERS_PHASE_1,			//finding top stop
	POSTERS_PHASE_2,			//finding bot stop
	POSTERS_PHASE_3,			//rolling to last poster
	POSTERS_CALIBRATION_DONE	//calibration done
};

char top_stop_bc[] = "99999988\0";
char bot_stop_bc[] = "99999995\0";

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
		//_calibrated = false;
	}

	void start_bc_timer(){
		_last_bc_timer.reset();
		_last_bc_timer.start();
	}

	/**
	 * Attach callback that is called when calibration is done.
	 *
	 * @param func function to be called
	 */
	void attach_calibration_done_cb(Callback<void(int8_t)> func){
		_cali_done_cb = callback(func);
	}

	/**
	 * Attach callback that is called on calibration timeout (barcode not recevied in expected time).
	 *
	 * @param func function to be called
	 */
	void attach_calibration_timeout_cb(Callback<void(void)> func){
		_cali_timeout_cb = callback(func);
	}

	/**
	 * This function should be called by upper layer when new barcode is received.
	 *
	 * @param rec pointer to received barcode
	 */
	void barcode_received_cb(barcode_t* rec){
		/*if(!_mm.is_controlled()){
			printf("poster manager dont own motors\n");
			return;
		}*/


		if(strcmp(rec->code,top_stop_bc) == 0){	//barcode is top stop
			if(_calibration_phase == POSTERS_PHASE_2){	//calibration phase is 2
				_calibration_phase = POSTERS_PHASE_3;	//switch to phase 3
				_calibration_timeout.detach();
				printf("running phase 3\n");
				float speed2[POSTER_MAX_CNT];
				speed2[_poster_cnt-1] = _speed[1];
				speed2[_poster_cnt-1] = _speed[1];

			    for(uint8_t i = _poster_cnt - 1; i>0; i--){
					printf("\tspeed[%d] = %f speed2 = %f ",i,_speed[i],speed2[i]);
					if(i < _poster_cnt - 1){
						float diff = _speed[i+1] - _speed[i];
						speed2[i] = speed2[i+1] + diff;
						printf("\t\t rozdil je %f speed2 = %f\n",diff,speed2[i]);
					}else{
						printf("\n");
					}
				}
				//float _dtu[POSTER_MAX_CNT];
				//float _dtd[POSTER_MAX_CNT];
				for(uint8_t i = 1; i<_poster_cnt; i++){
				    _dtu[i-1] = 0.58/_speed[i] + 0.05;
				    _dtd[i] = 0.78/speed2[i] + 0.13;
				    printf("\t\ti = %d, dt1 = %f dt2 = %f\n",i,_dtu[i-1],_dtd[i]);
				}
				_dtd[0] = _dtd[1];

				//stop with large overlap to cancel gravity and attach on stop done
				_mm.stop(0.05, callback(this,&PosterManager::_stop_done) );

				//print barcodes
				for(uint8_t i = 1; i <= _poster_cnt; i++){
					char temp[64];
					barcode_t *p = _get_poster_bc(i);
					EM1300::print_bc(temp,p);
					printf("poter %d bc %s\n",i,temp);
				}
			}else if(_mm.is_running_down()){
				//found top stop barcode when not expected
				_mm.stop();
			}
		}else if(strcmp(rec->code,bot_stop_bc) == 0){ //barcode is bot stop
			if(_calibration_phase == POSTERS_PHASE_1){	//calibration phase is 1
				_calibration_phase = POSTERS_PHASE_2;	//switch to phase 2

				//stop and attach on stop done
				_mm.stop( 0.4, callback(this,&PosterManager::_stop_done)  );
				printf("running phase 2\n");
			}else if(_mm.is_running_up()){
				//found bot stop barcode when not expected
				_mm.stop();
			}

			//reset and timer to since last poster
			_last_poster.reset();
			_last_poster.start();
		}else{
			//barcode received but it is not top or bot stop
			if(_calibration_phase == POSTERS_PHASE_2){
				//calibration phase is 2 (collecting posters)

				//stop, read and timer
				_last_poster.stop();
				int lp = _last_poster.read_ms();
				_last_poster.reset();
				_last_poster.start();

				_calibration_timeout.attach(callback(this,&PosterManager::_cali_to),POSTER_CALI_TIMEOUT);
				if(_poster_cnt == 0){	//if it is first poster - ignore timer
					_poster_bc[_poster_cnt] = *rec;	//add poster barcode to buffer
					_poster_cnt++;
				}else{
					//not first poster
					if(lp < 1000){
						printf("too short, probably the same poster\n");
					}else if(lp > 4000){
						printf("too long, prob skipped poster\n");
					}else if(_poster_cnt < POSTER_MAX_CNT){	//barcode received in expected time

						_poster_bc[_poster_cnt] = *rec; //add poster barcode to buffer

						printf("found poster no  %d after %d\n",_poster_cnt,lp);
						_speed[_poster_cnt]= 1700.0/lp;	// m/s
						_poster_cnt++;
					}else{
						printf("poster_cnt exceeded (too many posters)\n");
					}
				}
			}
			/*if(_calibration_phase == POSTERS_PHASE_3){
				printf("phase 3 attach\n");
				_stop_timeout.attach(callback(this,&PosterManager::_stop_wrapper),0.5250);
			}*/
			//calibration is done
			if(_calibration_phase == POSTERS_CALIBRATION_DONE){
				//calibration is done and barcode received
				if(_mm.is_running_up()){	//motors are running up
					//todo: odhadnout pole a poresit indexy (aktualni poster 2...4??
					//const float _dtu[] = {1.070882, 0.934589, 0.884352, 0.801589, 0.772765, 0.000000};
					if(_actual_poster > 1){
						//desired poster should be 2 or greater (barcode on first poster can be read only during calibration)
						//get desired barcode
						barcode_t *p = _get_poster_bc(_actual_poster-1);

						//print barcodes
						char temp[64];
						EM1300::print_bc(temp,p);
						printf("desired bc %s ",temp);
						EM1300::print_bc(temp,rec);
						printf("found %s ",temp);

						if(*p == *rec){	//found desired barcode
							printf("attaching %f for poster %d up\n",_dtu[_actual_poster-2],_actual_poster);

							//change stop timeout
							_stop_timeout.attach( callback(this,&PosterManager::_stop_wrapper), _dtu[_actual_poster-2]);
						}else{
							printf("\n");
						}
					}else{	//first poster desired, barcode not expected
						printf("asi prejeto\n");
					}

				}else if(_mm.is_running_down()){	//motors are running down
					//const float _dtd[] = {1.114147,1.114147,1.259408,1.332579,1.490758,1.561323,0.000000};
					barcode_t *p = _get_poster_bc(_actual_poster );
					char temp[64];
					EM1300::print_bc(temp,p);
					printf("desired bc %s ",temp);
					EM1300::print_bc(temp,rec);
					printf("found %s ",temp);
					if(*p == *rec){
						printf("attaching %f for poster %d down\n",_dtd[_actual_poster-1],_actual_poster);
						//change stop timeout
						_stop_timeout.attach( callback(this,&PosterManager::_stop_wrapper), _dtd[_actual_poster-1]);
					}else{
						printf("\n");
					}
				}else{
					//found barcode when stopped
				}
			}
		}
	}

	/**
	 * Set poster.
	 *
	 * @param post poster to be set
	 * @return 0 on success, -1 when calibration is not done, -2 when poster does not exist, -3 when running, -4 when poster already set, -5 when setting already in progress
	 */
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

		float time_run = _time_to_run(_actual_poster,post);	//get expected time to run
		printf("from %d to %d (max %d) is time %f\n",_actual_poster,post,_poster_cnt,time_run);

		int difference =  post - _actual_poster;	//num of posters to run
		_actual_poster = post;	//set desired poster as actual poster
		if(difference > 0){		//we should run up
			printf("running %d posters up\n",difference);
			_mm.run_up(50.0);
		}else{					//we should run down
			printf("running %d posters up\n",difference);
			_mm.run_down(50.0);
		}

		//attach stop timeout in expected time
		_stop_timeout.attach( callback(this,&PosterManager::_stop_wrapper), time_run/1000.0 );
		return 0;
	}

	int poster_up(){
		return set_poster(_actual_poster+1);
	}

	int poster_down(){
		return set_poster(_actual_poster-1);
	}

	int get_poster_count(){
		return _poster_cnt;
	}
	int get_poster_actual(){
		printf("get_poster_actual called\n");
		if(_calibration_phase != POSTERS_CALIBRATION_DONE){
			printf("calibration not done\n");
			return -1;
		}

		if (_setting_in_progress){
			return -2;
		}
		return _actual_poster;
	}


	/**
	 * Lock motors manager to be used by poster manager.
	 *
	 * @return  0 on success, -1 when other instance is holding motors manager
	 */
	int lock_mm(){
		return _mm.lock();
	}

	/**
	 * Unlock motors manager.
	 *
	 * @return 0 on success, -1 when other instance is holding motors manager
	 */
	int unlock_mm(){
		_calibration_phase = POSTERS_NOT_REQ;
		return _mm.unlock();
	}

	/**
	 * Run calibration proccess.
	 */
	int calibrate(){
		//check cal status first

		if(!_mm.is_controlled()){	//motors are owned by somebody else
			return -1;
		}
		printf("Calibrating.\n\n");
		_poster_cnt = 0;
		_mm.run_up(50.0);	//try to find bot stop
		_calibration_phase = POSTERS_PHASE_1;
		return 0;
	}
	bool is_calibrated(void){
		if(_calibration_phase == POSTERS_CALIBRATION_DONE){
			return true;
		} else {
			return false;
		}

	}

	//diagonal function for direction up
	float _fx(uint8_t k){
		//a*k+b; b - 0 plakatu na valci > 1 plakat na valci
		//k = 3 tzn. 3 plakaty na hornim valci > 4 plakaty na hornim valci (horni je pohaneny)
	    return 3000.0-150.0*(k-1);//3800.0 - 210.0*((float)k-1.0);//31.0*k*k-401.8*k+4022;//
	}

	//diagonal function for direction down
	float _fx2(uint8_t k){
		//a*k+b; b - 0 plakatu na valci > 1 plakat na valci
		//k = 3 tzn. 3 plakaty na spodnim valci > 4 plakaty na spodnim valci
		return 2850.0-175.0*(k-1);//3800.0 - 210.0*((float)k-1.0);//31.0*k*k-401.8*k+4022;//
	}

	/**
	 * Vypocet matice. Sčítání z plakátu na plakát (tj. 6 > 1 sečte 6 > 5 + 5 > 4 + ... + 2 > 1)
	 */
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
	uint8_t 	_calibration_phase;
	Timer		_last_poster;
	Timeout 	_stop_timeout;
	uint8_t 	_actual_poster;
	Timer 		_last_bc_timer;
	bool 		_setting_in_progress;

	/**
	 * Function to be called on when delayed stop required.
	 */
	void _stop_wrapper(){
		if(_calibration_phase == POSTERS_PHASE_3){
			//stopped in phase 3
			_actual_poster = 1;	//poster 1 set
			_setting_in_progress = false;

			//calibration will be done after both motors stop
			_mm.stop(0.075,callback(this,&PosterManager::_stopped_after_cali));
			return;
		}
		_last_bc_timer.stop();
		printf("stopping after %d ms on %d\n",_last_bc_timer.read_ms(),_actual_poster);
		if(_mm.is_running_down()){		//calibration done
			//motors running down stop with larger overlap
			_mm.stop(0.075,callback(this,&PosterManager::_stop_done));
			//_stop_done();
		}else{
			//motors running down stop with normal overlap
			_mm.stop(0.075,callback(this,&PosterManager::_stop_done));
			//_stop_done();
		}
	};

	/*
	 * Callback to be called when stop is done.
	 */
	void _stop_done(void){
		printf("stop done called\n");
		if(_calibration_phase == POSTERS_PHASE_2){
			//stop done and phase is 2 (now finding posters)
			_calibration_timeout.attach(callback(this,&PosterManager::_cali_to),POSTER_CALI_TIMEOUT);
			_mm.run_down(50.0,false);	//run down without gravity cancel
			return;
		}
		if(_calibration_phase == POSTERS_PHASE_3){
			//stop done and all posters found (now rolling to psoter 1)
			_mm.run_up();
			_stop_timeout.attach(callback(this,&PosterManager::_stop_wrapper),1.0);
			return;
		}
		if(_setting_in_progress){
			//stop done - setting poster done
			_setting_in_progress = false;
			return;
		}
	}

	/*
	 * Callback to be called when calibration is done.
	 */
	void _stopped_after_cali(){
		_calibration_phase = POSTERS_CALIBRATION_DONE;
		if(_cali_done_cb){
			_cali_done_cb.call(_poster_cnt);
		}
	}

	barcode_t* _get_poster_bc(uint8_t i){	//poster 1..._poster_cnt
		if(i > _poster_cnt){
			return NULL;
		}
		return &_poster_bc[_poster_cnt-i];
	}

	void _cali_to(){
		_mm.emergency_stop();
		_calibration_phase = POSTERS_NOT_REQ;
		if(_cali_timeout_cb){
			_cali_timeout_cb.call();
		}
	}

	Callback<void(int8_t)> _cali_done_cb;
	Callback<void(void)> _cali_timeout_cb;

	barcode_t _poster_bc[10];

	Timeout _calibration_timeout;
	float _speed[POSTER_MAX_CNT];
	float _dtd[POSTER_MAX_CNT];
	float _dtu[POSTER_MAX_CNT];
};



#endif /* POSTERMANAGER_H_ */
