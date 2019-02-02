/*
 * RollerManager.cpp
 *
 *  Created on: 9. 11. 2018
 *      Author: Viktor
 */



#include "RollerManager.h"
#include "Console.h"
#include "byzance_debug.h"
#include "ByzanceLogger.h"

REGISTER_DEBUG(RollerManager);

#define RollerManager_DEBUGGING 0

#ifdef __INT_LOG
#undef __INT_LOG
#endif

#if RollerManager_DEBUGGING
#define __INT_LOG(f_, ...) InterruptLogger::log("RM",(f_), ##__VA_ARGS__)
#else
#define __INT_LOG(f_, ...)
#endif



RollerManager::RollerManager(void){//piezo.write(0);
	//mm1.lock();
	_internal_error = ROLLER_NO_ERROR;
	_cali_failed_cnt = 0;
	_roller_thread.set_priority(osPriorityNormal);
	_roller_thread.start(callback(this, &RollerManager::thread_function));
};

int RollerManager::get_poster_count(void){
	return pm.get_poster_count();
}

int RollerManager::get_poster_now(void){
	return pm.get_poster_actual();
	// return _changer_now;
}
bool RollerManager::is_calibrated(void){
	return pm.is_calibrated();
}

bool RollerManager::get_poster_changing(){
	return poster_changing;
}


// Set new period
RollerError	RollerManager::set_changer_period(uint32_t period_ms){
	__INFO("call set_changer_period(%d)\n", period_ms);
	if(period_ms < ROLLERDRIVE_CHANGER_PERIOD_MIN){
		__WARNING("correcting period (underflow)\n");
		_changer_period_ms = ROLLERDRIVE_CHANGER_PERIOD_MIN;
		return ROLLER_ERROR_CHANGER_PERIOD_UNDERFLOW;
	} else {
		if(period_ms > ROLLERDRIVE_CHANGER_PERIOD_MAX){
			__WARNING("correcting period (overflow)\n");
			_changer_period_ms = ROLLERDRIVE_CHANGER_PERIOD_MAX;
			return ROLLER_ERROR_CHANGER_PERIOD_OVERFLOW;
		}
	}
	_changer_period_ms = period_ms;

	return ROLLER_NO_ERROR;
}

RollerError	RollerManager::set_changer_range(uint8_t start, uint8_t end){
	__INFO("call set_changer_range(%d, %d), cnt=%d\n", start, end, pm.get_poster_count());

	if((start > end) || (start == 0) || (end > pm.get_poster_count())){
		return ROLLER_ERROR_CHANGER_RANGE_OUT_OF_RANGE;
	}

	_changer_poster_start = start;
	_changer_poster_end = end;
	return ROLLER_NO_ERROR;
}




RollerError RollerManager::start_calibration(void){

	if (br->get_state() == EM1300_CONFIGURED){
		br->LED_sleep(false);
	}

	if (pm.calibrate() == POSTER_NO_ERROR){
		return ROLLER_NO_ERROR;
	} else {

		if (br->get_state() == EM1300_CONFIGURED){
			br->LED_sleep(true);
		}
		return ROLLER_ERROR_MOTORS_NOT_CONTROLLED_BY_POSTERMANAGER;
	}
}

void RollerManager::attach_error_cb(Callback<void(RollerError)> func){
	_error_cb = callback(func);
}

void RollerManager::attach_poster_changing_cb(Callback<void(int)> func){
	_poster_changing_cb = callback(func);
}

void  RollerManager::attach_poster_reached_cb(Callback<void(int)> func){
	_poster_reached_cb = callback(func);
}


RollerError RollerManager::get_barcode_state(){
	if(br){
		switch (br->get_state()){
			case EM1300_CONFIGURED:
				return ROLLER_NO_ERROR;
			case EM1300_CONFIGURATION_TIMEOUT:
				return ROLLER_ERROR_EM1300_CONFIGURATION_TIMEOUT;
			case EM1300_WAITING_FOR_REPLY:
				return ROLLER_ERROR_EM1300_WAITING_FOR_REPLY;
			case EM1300_SENDING_CONFIG:
				return ROLLER_ERROR_EM1300_SENDING_CONFIG;
			default:
				return ROLLER_ERROR_EM1300_UNIMPLEMENTED_ERROR;
		}
	}

	// Barcode reader object does not exist
	return ROLLER_ERROR_EM1300_READER_NOT_EXIST;
}

RollerError RollerManager::get_internal_error(){
	return _internal_error;
}


void RollerManager::_epic_error_occured(int err){
	__ERROR("epic error (%d) occured on poster manager, unlocking\n",err);
	pm.unlock_mm();
	switch(err){
		case POSTER_EPIC_ERROR_CALI_BARCODE_TIMEOUT:
			_handle_error_event(ROLLER_ERROR_NO_BOTTOM_STOP);
			break;
		case POSTER_EPIC_ERROR_NO_BARCODE:
			_handle_error_event(ROLLER_ERROR_NO_BARCODES);
			break;
		default:
			__ERROR("unknown error %d\n",err);
	}
}

void RollerManager::_poster_reached(int num){
	// Turn off code scanner
	if (br->get_state() == EM1300_CONFIGURED){
		br->LED_sleep(true);
	}

	// Call callback with actual poster number.
	if(_poster_reached_cb){
		_poster_reached_cb.call(_changer_now);
	}
}




void RollerManager::print_logger_error(){
	__INT_LOG("logger errors: %d\n",InterruptLogger::get_alloc_error());
}



void RollerManager::poster_changer(){
	static bool direction = 1;
	if(!poster_changing){
		return;
	}

	_changer_now = pm.get_poster_actual();
	__TRACE("changer dir = %d, get_poster_actual=%d\n", direction, _changer_now);

	if(_changer_now < 0){
		__ERROR("changer chyba: %d\n\n", _changer_now);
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
				if (br->get_state() == EM1300_CONFIGURED){
					br->LED_sleep(false);
				}
				_changer_now++;
			}else{
				__WARNING("Changer UP error rc=%d\n", rc);
			}
		}else{
			int rc = pm.poster_down();
			if(rc == 0){
				_changer_now--;
				if (br->get_state() == EM1300_CONFIGURED){
					br->LED_sleep(false);
				}
			}else{
				__WARNING("Changer DOWN error rc=%d\n", rc);
			}
		}

		// Call callback with actual poster (motors are running to reach this poster at the moment).
		if(_poster_changing_cb){
			_poster_changing_cb.call(_changer_now);
		}
	}
	evt.call_in(_changer_period_ms, this, &RollerManager::poster_changer);
}


void RollerManager::calibrate_wrap(){
	br->LED_sleep(false);
	pm.calibrate();
}


void RollerManager::thread_function(void){
	poster_changing = true;

	//interrupt logger
	InterruptLogger::init(&evt);

	//init piezo
	piezo = new PwmOut(CLV_PIEZO_PIN);
	piezo->write(0.0);
	piezo->period_us(336);

	piezo->write(0.5);
	ThisThread::sleep_for(250);
	piezo->write(0.0);
	ThisThread::sleep_for(250);
	piezo->write(0.5);
	ThisThread::sleep_for(250);
	piezo->write(0.0);


	//init and handle barcode reader
	br = new EM1300(CLV_EM1300_PIN_TX, CLV_EM1300_PIN_RX);
	if(br->get_state()){
		_handle_error_event(ROLLER_ERROR_BARCODE_READER_INIT);
		__ERROR("barcode reader init error %d\n",br->get_state());
	}
	br->attach_new_barcode_cb(evt.event(this, &RollerManager::new_bc_wrap));
	if (br->get_state() == EM1300_CONFIGURED){
		br->LED_sleep(false);
	}


	// Poster manager
	pm.attach_calibration_timeout_cb(evt.event(this, &RollerManager::calibration_failed));
	pm.attach_calibration_done_cb(evt.event(this, &RollerManager::start_poster_change));
	pm.attach_epic_error_cb(evt.event(callback(this, &RollerManager::_epic_error_occured)));
	pm.attach_poster_reached_cb(evt.event(callback(this, &RollerManager::_poster_reached)));



	//init and handle remote controller after power on
	rm = new RMController(CLV_RM_ONOFF, CLV_RM_DOWN, CLV_RM_UP, CLV_RM_MAN, CLV_RM_CONN, CLV_RM_XX);
	rm->attach_pushed(evt.event(this, &RollerManager::button_pushed));
	rm->attach_released(evt.event(this, &RollerManager::button_released));

	// If NOT in manual mode and EM1300 scanner configured, start calibration wrap
	if(rm->get_state(RMControllerMAN) && br->get_state() == EM1300_CONFIGURED){
		pm.lock_mm();
		evt.call_in(2000, this, &RollerManager::calibrate_wrap);
		poster_changing = true;
	} else {
		mm1.lock();

		// If in manual mode, set init value to internal state (to read valid feedback from RollerManager)
		if(!rm->get_state(RMControllerMAN)){
			_handle_error_event(ROLLER_ERROR_IN_MANUAL);
		}

		// If motor break is NOT active, turns motor off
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



void RollerManager::start_poster_change(int8_t poster_count){
	_internal_error = ROLLER_NO_ERROR;
	_cali_failed_cnt = 0;
	__INFO("Calibration done!!! (poster count=%d)\n\n", poster_count);
	poster_changing = true;
	if (br->get_state() == EM1300_CONFIGURED){
		br->LED_sleep(true);
	}

	// Define default values for poster changing
	_changer_period_ms = ROLLERDRIVE_CHANGER_PERIOD_DEFAULT;
	_changer_now = pm.get_poster_actual();
	_changer_poster_start = 1;
	_changer_poster_end = pm.get_poster_count();
	evt.call_in(10000, this, &RollerManager::poster_changer);	// Call poster_changer after xxx ms firstime

	__DEBUG("Poster changer start with T=%dms, range <%d, %d>, actual poster %d\n", _changer_period_ms, _changer_poster_start, _changer_poster_end, _changer_now);
}



/**
 * logic level on MCU goes from 1 to 0
 */
void RollerManager::button_pushed(uint8_t but){
	__INT_LOG("Pushed button %d\n",but);
	switch(but){
		case RMControllerDOWN:
			if(!rm->get_state(RMControllerMAN)){
				__INT_LOG("running motors down\n");
					mm1.run_down(50.0);
			}else{
				__INT_LOG("Run poster DOWN.\n");

				if (br->get_state() == EM1300_CONFIGURED){
					br->LED_sleep(false);
				}
				pm.poster_down();
			}
		break;

		case RMControllerUP:
			if(!rm->get_state(RMControllerMAN)){
				__INT_LOG("running motors down\n");
				mm1.run_up(50.0);
			}else{
				__INT_LOG("Run poster UP.\n");

				if (br->get_state() == EM1300_CONFIGURED){
					br->LED_sleep(false);
				}
				pm.poster_up();
			}
		break;

		case RMControllerMAN:
			__INT_LOG("Button MANUAL: manual active\n");
			pm.unlock_mm();
			mm1.lock();
			poster_changing = false;

			_handle_error_event(ROLLER_ERROR_IN_MANUAL);
			if (br->get_state() == EM1300_CONFIGURED) {
				br->LED_sleep(true);
			}
		break;

		case RMControllerXX:
			__INT_LOG("Button BRAKE: ");

			// Manual mode switch = 1  -> LED in OC is lighting -> logic level on MCU is 0
			if(!rm->get_state(RMControllerMAN)){
				// Brake switch = 1 -> brake active -> LED in OC is lighting -> logic level on MCU is 0
				mm1.power_on();
				__INT_LOG("turn ON\n");
			} else {
				__INT_LOG("available in manual mode only\n");
			}
		break;

		default:
			__INT_LOG("unknown button\n");
	}
}


/**
 * logic level on MCU goes from 1 to  0
 */
void RollerManager::button_released(uint8_t but){
	__INT_LOG("Released button %d\n",but);
	switch(but){
		case RMControllerDOWN:
		case RMControllerUP:
			if(!rm->get_state(RMControllerMAN)){
				__INT_LOG("stopping motors\n");
				mm1.stop();

				// Manual mode switch = 1  -> LED in OC is lighting -> logic level on MCU is 0
				if(!rm->get_state(RMControllerXX)){
					// Brake switch = 1 -> brake active -> LED in OC is lighting -> logic level on MCU is 0
					mm1.power_on();
					__INT_LOG("turn brake ON\n");
				} else {
					mm1.power_off();
					__INT_LOG("turn brake OFF\n");
				}
			}
		break;

		case RMControllerMAN:
			__INT_LOG("Button MANUAL: automatic active\n");
			mm1.unlock();
			if(br->get_state() == EM1300_CONFIGURED){
				br->LED_sleep(false);

				pm.lock_mm();
				poster_changing = true;
				evt.call(this, &RollerManager::calibrate_wrap);
			}else{
				__INT_LOG("cant lock poster manager - barcode reader not properly initiated\n");
			}

		break;

		case RMControllerXX:
			__INT_LOG("Button BRAKE: ");

			// Manual mode switch = 1  -> LED in OC is lighting -> logic level on MCU is 0
			if(!rm->get_state(RMControllerMAN)){
				// Brake switch = 1 -> brake active -> LED in OC is lighting -> logic level on MCU is 0
				mm1.power_off();
				__INT_LOG("turn OFF\n");
			} else {
				__INT_LOG("available in manual mode only\n");
			}
		break;

		default:
			__INT_LOG("unknown button\n");
	}
}


void RollerManager::piezo_stop(){
	piezo->write(0.0);
}

void RollerManager::new_bc(){
	br_timer.stop();
	//int time_from_last = br_timer.read_ms();
	//__INT_LOG("new barcode in %d ms\n",time_from_last);
	br_timer.reset();
	br_timer.start();
	barcode_t* rec = br->get_next();

	piezo->write(0.5);
	evt.call_in(100, this, &RollerManager::piezo_stop);


	static barcode_t last;
	if(*rec == last){

	}else{
		char pole[32];
		 if (strcmp(rec->code,"!99900102;^^^^")==0)				{sprintf(pole,"Led Off\n");}
		 else if (strcmp(rec->code,"@@@@")==0)							{sprintf(pole, "instruction\n");}
		 else if (strcmp(rec->code,"^^^^")==0)						{sprintf(pole, "Led ON\n");}
		 else 																					{sprintf(pole, "BC: %s\n", rec->code);}

		__INT_LOG(pole);
	}
	memcpy(&last,rec,sizeof(last));

/*	__INT_LOG("bc ptr %p len %d: ",rec, rec->len);
	for(uint8_t i = 0; i < rec->len; i++){
		__INT_LOG("%c",rec->code[i]);
	}*/

	if(rec != NULL){
		if(EM1300::ean8_checksum(rec)){
			pm.barcode_received_cb(rec);
		}else{
			__INT_LOG("invalid code\n");
		}
		br->delete_code(rec);
	}
}



void RollerManager::new_bc_wrap(){
	pm.start_bc_timer();
	evt.call(this, &RollerManager::new_bc);
}


void RollerManager::mot_err_occ(bool occ){
	if(occ){
		__INT_LOG("motor error occured\n\n");
	}else{
		__INT_LOG("motor error released\n\n");
	}
}

void RollerManager::calibration_failed(){
	if(_cali_failed_cnt < 3){
		_cali_failed_cnt++;
		//Console::warn("Calibration failed, retry\n");
		__WARNING("Calibration failed, retry\n");
		evt.call_in(2000, this, &RollerManager::calibrate_wrap);
		_handle_error_event(ROLLER_ERROR_CALIBRATION_FAILED_RETRY);
	}else{
		//Console::error("Calibration failed too many times.\n");
		__ERROR("Calibration failed too many times.\n");
		pm.unlock_mm();
		_handle_error_event(ROLLER_ERROR_CALIBRATION_FAILED_NO_RETRY);
	}
	if (br->get_state() == EM1300_CONFIGURED){
		br->LED_sleep(true);
	}
}

void RollerManager::_handle_error_event(RollerError err){
	switch(err){
		case ROLLER_ERROR_BARCODE_READER_INIT:
			_internal_error = ROLLER_ERROR_BARCODE_READER_INIT;
			break;
		case ROLLER_ERROR_CALIBRATION_FAILED_RETRY:
			//do nothing
			break;
		case ROLLER_ERROR_CALIBRATION_FAILED_NO_RETRY:
			_internal_error = ROLLER_ERROR_CALIBRATION_FAILED_NO_RETRY;
			break;
		case ROLLER_ERROR_NO_BARCODES:
			_internal_error = ROLLER_ERROR_NO_BARCODES;
			break;
		case ROLLER_ERROR_NO_BOTTOM_STOP:
			_internal_error = ROLLER_ERROR_NO_BOTTOM_STOP;
			break;
		case ROLLER_ERROR_IN_MANUAL:
			// It's not real error, it just holds internal roller state corresponding to the reality
			_internal_error = ROLLER_ERROR_IN_MANUAL;
			break;
		default:
			__TRACE("Unhandled error case %d\n", (uint32_t) err);
	}

	// If some callback attached, public the state (error) number.
	if(_error_cb){
		_error_cb.call(err);
	}
}
