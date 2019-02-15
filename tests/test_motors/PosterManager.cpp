/*
 * PosterManager.cpp
 *
 *  Created on: 27. 8. 2018
 *      Author: martin
 */


#include "ByzanceLogger.h"
#include "byzance_debug.h"
#include "PosterManager.h"
#include "InterruptLogger.h"


REGISTER_DEBUG(CLV_PosterManager);

const char top_stop_bc[] = "99999988\0";
const char bot_stop_bc[] = "99999995\0";

#define POSTERMANAGER_DEBUGGING 0

#ifdef __INT_LOG
#undef __INT_LOG
#endif

#if POSTERMANAGER_DEBUGGING
#define __INT_LOG(f_, ...) InterruptLogger::log("PosterManager",(f_), ##__VA_ARGS__)
#else
#define __INT_LOG(f_, ...)
#endif

void PosterManager::start_bc_timer(){
	_last_bc_timer.reset();
	_last_bc_timer.start();
}

/**
 * Attach callback that is called when calibration is done.
 *
 * @param func function to be called
 */
void PosterManager::attach_calibration_done_cb(Callback<void(int8_t)> func){
	__TRACE("attaching _cali_done_cb\n");
	_cali_done_cb = callback(func);
}

/**
 * Attach callback that is called on calibration timeout (barcode not recevied in expected time).
 *
 * @param func function to be called
 */
void PosterManager::attach_calibration_timeout_cb(Callback<void(void)> func){
	__TRACE("attaching _cali_timeout_cb\n");
	_cali_timeout_cb = callback(func);
}

void PosterManager::attach_epic_error_cb(Callback<void(int)> func){
	__TRACE("attaching _epic_error_cb\n");
	_epic_error_cb = callback(func);
}


void PosterManager::attach_poster_reached_cb(Callback<void(int)> func){
	_poster_reached_cb = callback(func);
}

/**
 * This function should be called by upper layer when new barcode is received.
 *
 * @param rec pointer to received barcode
 */
void PosterManager::barcode_received_cb(barcode_t* rec){
	/*if(!_mm.is_controlled()){
		printf("poster manager dont own motors\n");
		return;
	}*/

	if(_calibration_phase == POSTERS_PHASE_1){
		__TRACE("###\trecevied some barcode while finding bottom stop - detaching\n");
		_calibration_timeout.detach();
	}
	if(strcmp(rec->code,top_stop_bc) == 0){	//barcode is top stop
		if(_calibration_phase == POSTERS_PHASE_2){	//calibration phase is 2
			_calibration_phase = POSTERS_PHASE_3;	//switch to phase 3
			_calibration_timeout.detach();
			__TRACE("running phase 3\n");
			float speed2[POSTER_MAX_CNT];
			speed2[_poster_cnt-1] = _speed[1];
			speed2[_poster_cnt-1] = _speed[1];

		    for(uint8_t i = _poster_cnt - 1; i>0; i--){
		    	__TRACE("\tspeed[%d] = %f speed2 = %f ", i, _speed[i], speed2[i]);
				if(i < _poster_cnt - 1){
					float diff = _speed[i+1] - _speed[i];
					speed2[i] = speed2[i+1] + diff;
					__TRACE("\t\t rozdil je %f speed2 = %f\n", diff, speed2[i]);
				}else{
					__TRACE("\n");
				}
			}
			//float _dtu[POSTER_MAX_CNT];
			//float _dtd[POSTER_MAX_CNT];
			for(uint8_t i = 1; i<_poster_cnt; i++){
			    _dtd[i - 0] = (0.028/_speed[i] + 0.965)*POSTER_RATIO;
			    _dtu[i - 1] = (0.21/speed2[i] + 1.0)*POSTER_RATIO;
			    //_dtu[i - 1] = (-0.020214)*i*i + 0.058957*i + 2.4880;

			    __TRACE("\t\ti = %d, dtu[%d] = %f, dtd[%d-1] = %f\n", i, i, _dtu[i], i, _dtd[i-1]);
			}
			if(_poster_cnt == 2){
				_dtu[0] = _dtd[1]*1.4;
			}else{
				_dtu[0] = _dtu[1]*0.99;
			}

			__TRACE("Debug:\n");
			for(uint8_t i = 0; i < POSTER_MAX_CNT; i++){
				__TRACE("\t\tdtu[%d] = %f, dtd[%d] = %f\n", i, _dtu[i], i, _dtd[i]);
			}


			//stop with large overlap to cancel gravity and attach on stop done
			_mm.stop(0.4, callback(this,&PosterManager::_stop_done) );

			//print barcodes
			for(uint8_t i = 1; i <= _poster_cnt; i++){
				char temp[64];
				barcode_t *p = _get_poster_bc(i);
				EM1300::print_bc(temp,p);
				__TRACE("poster %d bc %s\n",i,temp);
			}
		}else if(_mm.is_running_down()){
			//found top stop barcode when not expected
			_mm.stop();
		}
	}else if(strcmp(rec->code,bot_stop_bc) == 0){ //barcode is bot stop
		if(_calibration_phase == POSTERS_PHASE_1){	//calibration phase is 1
			_calibration_timeout.detach();
			_calibration_phase = POSTERS_PHASE_2;	//switch to phase 2

			//stop and attach on stop done
			_mm.stop( 0.4, callback(this,&PosterManager::_stop_done)  );
			__INFO("running phase 2\n");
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
			float lp = _last_poster.read_ms()/POSTER_RATIO;
			_last_poster.reset();
			_last_poster.start();

			_calibration_timeout.attach(callback(this,&PosterManager::_cali_to), POSTER_CALI_TIMEOUT);
			if(_poster_cnt == 0){	//if it is first poster - ignore timer
				_poster_bc[_poster_cnt] = *rec;	//add poster barcode to buffer
				_poster_cnt++;
			}else{
				//not first poster
				if(lp < 1000){
					__WARNING("too short, probably the same poster\n");
				}else if(lp > 4000){
					__ERROR("too long, prob skipped poster\n");
				}else if(_poster_cnt < POSTER_MAX_CNT){	//barcode received in expected time

					_poster_bc[_poster_cnt] = *rec; //add poster barcode to buffer

					__INFO("found poster no  %d after %dms\n",_poster_cnt, (uint32_t)lp);
					_speed[_poster_cnt]= 1700.0/lp;	// m/s
					_poster_cnt++;
				}else{
					__ERROR("poster_cnt exceeded (too many posters)\n");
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
					barcode_t *p = _get_poster_bc(_actual_poster - 0);

					//print barcodes
					char temp[64];
					EM1300::print_bc(temp, p);
					__TRACE("desired barcode '%s'\n",temp);
					EM1300::print_bc(temp, rec);
					__TRACE("found barcode '%s'\n",temp);

					if(*p == *rec){	//found desired barcode
						__INFO("attaching STOP in %dms for poster %d up\n", (uint32_t)(_dtu[_actual_poster-2] * 1000), _actual_poster);

						_rolls_without_bc = 0;
						//change stop timeout
						_stop_timeout.attach( callback(this,&PosterManager::_stop_wrapper), _dtu[_actual_poster-2]);
					}else{
						__ERROR("found unexpected barcode\n");
						_cali_to();
					}
				}else{	//first poster desired, barcode not expected
					__ERROR("asi prejeto\n");
				}

			}else if(_mm.is_running_down()){	//motors are running down
				//const float _dtd[] = {1.114147,1.114147,1.259408,1.332579,1.490758,1.561323,0.000000};
				barcode_t *p = _get_poster_bc(_actual_poster + 1);
				char temp[64];
				EM1300::print_bc(temp, p);
				__TRACE("desired barcode '%s'\n",temp);
				EM1300::print_bc(temp,rec);
				__TRACE("found barcode '%s'\n",temp);
				if(*p == *rec){
					__INFO("attaching STOP in %dms for poster %d down\n", (uint32_t)(_dtd[_actual_poster - 0] * 1000), _actual_poster);
					_rolls_without_bc = 0;
					//change stop timeout
					_stop_timeout.attach( callback(this,&PosterManager::_stop_wrapper), _dtd[_actual_poster - 0]);
				}else{
					__ERROR("found unexpected barcode\n");
					_cali_to();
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
int PosterManager::set_poster(uint8_t post){
	__TRACE("set poster %d called\n",post);
	if(_calibration_phase != POSTERS_CALIBRATION_DONE){
		__WARNING("calibration not done\n");
		return -1;
	}
	if(post > _poster_cnt || post == 0){
		__WARNING("requesting nonexisting poster %d of %d\n", post, _poster_cnt);
		return -2;
	}
	if(_mm.is_running()){
		__WARNING("we are running now\n");
		return -3;
	}
	if(_actual_poster == post){
		__WARNING("requested poster already set\n");
		return -4;
	}
	if(_setting_in_progress){
		__WARNING("already in progess\n");
		return -5;
	}
	_setting_in_progress = true;


	float time_run = _time_to_run(_actual_poster, post);	//get expected time to run
	__TRACE("from %d to %d (max %d) is time %dms\n", _actual_poster, post, (uint32_t)_poster_cnt, (uint32_t)time_run);

	int difference =  post - _actual_poster;	//num of posters to run
	_actual_poster = post;	//set desired poster as actual poster
	_run_time.reset();
	_run_time.start();
	_rolls_without_bc++;
	if(difference > 0){		//we should run up
		__INFO("running %d posters up\n",difference);
		_mm.run_up(50.0);
	}else{					//we should run down
		__INFO("running %d posters down\n",difference);
		_mm.run_down(50.0);
	}

	//attach stop timeout in expected time
	_stop_timeout.attach( callback(this,&PosterManager::_stop_wrapper), time_run/1000.0 );
	return 0;
}

int PosterManager::poster_up(){
	__TRACE("called\n");
	return set_poster(_actual_poster+1);
}

int PosterManager::poster_down(){
	__TRACE("called\n");
	return set_poster(_actual_poster-1);
}

int PosterManager::get_poster_count(){
	return _poster_cnt;
}
int PosterManager::get_poster_actual(){
	__TRACE("called\n");
	if(_calibration_phase != POSTERS_CALIBRATION_DONE){
		__WARNING("calibration not done\n");
		return -1;
	}

	if (_setting_in_progress){
		__WARNING("setting in progress\n");
		return -2;
	}
	return _actual_poster;
}


/**
 * Lock motors manager to be used by poster manager.
 *
 * @return  0 on success, -1 when other instance is holding motors manager
 */
int PosterManager::lock_mm(){
	__TRACE("trying to lock MotorsManager\n");
	return _mm.lock();
}

/**
 * Unlock motors manager.
 *
 * @return 0 on success, -1 when other instance is holding motors manager
 */
int PosterManager::unlock_mm(){
	__TRACE("unlocking MotorsManager\n");
	_calibration_phase = POSTERS_NOT_REQ;
	return _mm.unlock();
}

/**
 * Run calibration proccess.
 */
PosterManagerError PosterManager::calibrate(){
	//check cal status first
	__TRACE("calibration requested\n");
	if(!_mm.is_controlled()){	//motors are owned by somebody else
		__WARNING("requesting calibration when motors are not controlled by PosterManager\n");
		return POSTER_EPIC_MOTORS_NOT_CONTROLLED_BY_POSTERMANAGER;
	}
	__INFO("Calibrating\n");
	_poster_cnt = 0;
	_calibration_phase = POSTERS_PHASE_1;
	_calibration_timeout.attach(callback(this,&PosterManager::_cali_to), 7.0*POSTER_RATIO);
	_mm.run_up(50.0);	//try to find bot stop
	return POSTER_NO_ERROR;
}
bool PosterManager::is_calibrated(void){
	if(_calibration_phase == POSTERS_CALIBRATION_DONE){
		return true;
	} else {
		return false;
	}

}

//diagonal function for direction up
float PosterManager::_fx(uint8_t k){
	//a*k+b; b - 0 plakatu na valci > 1 plakat na valci
	//k = 3 tzn. 3 plakaty na hornim valci > 4 plakaty na hornim valci (horni je pohaneny)
    return 3284.3-145.1*(k);//3800.0 - 210.0*((float)k-1.0);//31.0*k*k-401.8*k+4022;//
}

//diagonal function for direction down
float PosterManager::_fx2(uint8_t k){
	//a*k+b; b - 0 plakatu na valci > 1 plakat na valci
	//k = 3 tzn. 3 plakaty na spodnim valci > 4 plakaty na spodnim valci
	return 3033.9-92.29*(k);//3800.0 - 210.0*((float)k-1.0);//31.0*k*k-401.8*k+4022;//
}

/**
 * Vypocet matice. Sčítání z plakátu na plakát (tj. 6 > 1 sečte 6 > 5 + 5 > 4 + ... + 2 > 1)
 */
float PosterManager::_time_to_run(uint8_t ii, uint8_t jj){  //i sloupec j radek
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
    return sum*POSTER_RATIO;
}

/**
 * Function to be called on when delayed stop required. ISR context.
 */
void PosterManager::_stop_wrapper(){
	if(_calibration_phase == POSTERS_PHASE_3){
		__INT_LOG("requesting to stop in phase 3\n");
		//stopped in phase 3
		_actual_poster = 1;	//poster 1 set
		_setting_in_progress = false;

		//calibration will be done after both motors stop
		_mm.stop(0.075,callback(this,&PosterManager::_stopped_after_cali));
		return;
	}
	_last_bc_timer.stop();
	__INT_LOG("stopping after %d ms on %d\n",_last_bc_timer.read_ms(),_actual_poster);
	if(_rolls_without_bc > 10){
		_mm.emergency_stop();
		__INT_LOG("poster manager did not received barcode too many times; emergency stopping\n");
		if(_epic_error_cb){
			__INT_LOG("calling epic error callback\n");
			_epic_error_cb.call(POSTER_EPIC_ERROR_NO_BARCODE);
		}
	}

	__INT_LOG("without barcode = %d\n",_rolls_without_bc);
	if(_mm.is_running_down()){		//calibration done
		__INT_LOG("requesting to stop after setting poster after %d ms\n",_run_time.read_ms());
		//motors running down stop with larger overlap
		_mm.stop(0.2750,callback(this,&PosterManager::_stop_done));
		//_stop_done();
	}else{
		__INT_LOG("requesting to stop after setting poster after %d ms\n",_run_time.read_ms());
		//motors running down stop with normal overlap
		_mm.stop(0.2750,callback(this,&PosterManager::_stop_done));
		//_stop_done();
	}
};

/*
 * Callback to be called when stop is done. ISR context.
 */
void PosterManager::_stop_done(void){

	if(_calibration_phase == POSTERS_PHASE_2){
		__INT_LOG("stop done in phase 2\n");
		//stop done and phase is 2 (now finding posters)
		_calibration_timeout.attach(callback(this,&PosterManager::_cali_to),POSTER_CALI_TIMEOUT);
		_mm.run_down(50.0,false);	//run down without gravity cancel
		return;
	}
	if(_calibration_phase == POSTERS_PHASE_3){
		__INT_LOG("stop done in phase 3\n");
		//stop done and all posters found (now rolling to poster 1)
		_mm.run_up();
		_stop_timeout.attach(callback(this,&PosterManager::_stop_wrapper), 8.9);	// pro ctecce nahore CLV zde bylo 1.0s
		return;
	}
	if(_setting_in_progress){
		__INT_LOG("stop done after setting poster\n");
		//stop done - setting poster done
		_setting_in_progress = false;

		// New poster reached at the moment. Call callback with actual poster number.
		if(_poster_reached_cb){
			_poster_reached_cb.call(_actual_poster);
		}
		return;
	}
}

/*
 * Callback to be called when calibration is done. ISR context.
 */
void PosterManager::_stopped_after_cali(){
	_calibration_phase = POSTERS_CALIBRATION_DONE;
	__INT_LOG("calibration done\n");
	if(_cali_done_cb){
		__INT_LOG("calling calibration done callback\n");
		_cali_done_cb.call(_poster_cnt);
	}
}

barcode_t* PosterManager::_get_poster_bc(uint8_t i){	//poster 1..._poster_cnt
	if(i > _poster_cnt){
		return NULL;
	}
	return &_poster_bc[_poster_cnt-i];
}

/*
 * Callback to be called when calibration timeout. ISR context.
 */
void PosterManager::_cali_to(){
	_mm.emergency_stop();
	if(_calibration_phase == POSTERS_PHASE_1){ //timeout while finding bottom stop
		__INT_LOG("timeout while finding bottom stop\n");
		if(_epic_error_cb){
			_epic_error_cb.call(POSTER_EPIC_ERROR_CALI_BARCODE_TIMEOUT);
		}
		return;
	}
	_calibration_phase = POSTERS_NOT_REQ;
	__INT_LOG("calibration timeout\n");
	if(_cali_timeout_cb){
		__INT_LOG("calling calibration timeout callback\n");
		_cali_timeout_cb.call();
	}
}
