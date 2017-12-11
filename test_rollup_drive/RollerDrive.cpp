/*
 * RollerDrive.cpp
 *
 *  Created on: 10. 11. 2017
 *      Author: Viktor
 */


#include "RollerDrive.h"



RollerDrive::RollerDrive(void){
	_rm_up = new DigitalIn(Y02);
	_rm_down = new DigitalIn(Y03);
	_rm_xxx = new DigitalIn(Y04);
	_rm_onoff = new DigitalIn(Y05);

	_rm_connected = new DigitalIn(Y06);
	_rm_automan = new DigitalIn(Y07);
	_sens_light = new DigitalIn(Y09);

	ul1 = new DigitalOut(Y12);
	ul2 = new DigitalOut(Y13);
	ul3 = new DigitalOut(Y14);

	_piezo = new PwmOut(Y08);


	_expander = new PCA9536(X07,X06);
	_ticker = new Ticker();
	_thread = new Thread();
	_timer = new Timer;


	for(uint8_t i = 0; i < ROLLERDRIVE_LIGHT_AVG; i++){
		_sens_light_array[i] = false;	// Sensor output is active in logic low (false value)
	}
	_sens_light_cntr = 0;
	_sens_light_mark_previos = false;
	_sens_light_mark = false;

	_edge_time = 0;
	_edge_time_previos = 0;

	_poster_cnt = 0;

	_calibration_mode = 0;
	_automatic_mode = 0;

	_piezo->period_us(366); //inicializace 400 Hz - 2500

	_expander->set_value(0);
	Thread::wait(20);
	_expander->set_all_outputs();


	//remove
	//remove
	//remove
	//remove
	_calibration_finished = true;
	_poster_cnt = 4;
	_poster_position = 1;
	//remove - end
	//remove - end
	//remove - end

	// Start the roller thread
	_thread->start(callback(this, &RollerDrive::_thread_function));


}




void RollerDrive::_thread_function(void){
	 static osEvent evt;


	// Start ticker for periodic light sensor measurement
	//_ticker->attach(this, &RollerDrive::sens_light_read, 0.01);
	_ticker->attach(callback(this, &RollerDrive::_sens_light_read), 0.008);


	_timer->reset();
	_timer->start();

	ROLLERDRIVE_DEBUG("RollerDrive: thread started\n");

	while(1){
		// Light sensor edge found?
		edge = ROLLERDRIVE_EVENT_NONE;
		if((evt.status == osEventSignal) && (evt.value.signals & 0x01)){
			edge = _proccess_time_edge(_edge_time - _edge_time_previos);

			// Byla to nevalidni detekce znacky posteru (glitch)?
			if((edge == ROLLERDRIVE_EVENT_POSTER_MARK) && (edge_previous == ROLLERDRIVE_EVENT_POSTER_MARK) && ((_timer->read_ms() - _edge_event_time_previos) < 2000)){
				ROLLERDRIVE_WARNING("INVALID DETECTION: edge=%d, edge_previous=%d\n", edge, edge_previous);
				edge = ROLLERDRIVE_EVENT_NONE;
			}
			_edge_event_time_previos = _timer->read_ms();

			ROLLERDRIVE_INFO("edge pickedup: %d\n", edge);
			edge_previous = edge;

		}


		//ROLLERDRIVE_TRACE("_rm_connected->read()=%d, _rm_automan->read()=%d\n", _rm_connected->read(), _rm_automan->read());

		// Remote controler connected
		if(_rm_connected->read()){
			// CLV switch - Manual control
			if(_rm_automan->read() == 0){
				_manual_mode_function();
			}

			// CLV switch - Automatic control
			else{
				// Start automatic mode
				if((_rm_onoff->read() == 0) && (_calibration_finished == true)){
					ROLLERDRIVE_INFO("beep - Start automatic mode\n");
					beep(3, 200);

					_automatic_mode = ROLL_UP_AUTOMATIC_MODE_UP;		// Start automatic mode
					_edge_event_time_previos = 0;
					ROLLERDRIVE_INFO("AUTO - start\n");
				}

				// Run CLV calibration
				if(_rm_xxx->read() && (_calibration_mode == 0)){
					_calibration_mode = 1;
				}

				// Calibration procedure
				if(_calibration_mode > 0){
					_calibration_mode_function();
				}

				// Poster automatic changing
				if((_automatic_mode > 0)){
					_automatic_mode_function();
				}

				// Set poster mode
				if(_set_poster_mode > 0){
					_set_poster_mode_function();
				}
			}
		}
		evt = Thread::signal_wait(0x01, 50);
	}
}

void RollerDrive::_calibration_mode_function(void){
	ROLLERDRIVE_TRACE("Calibration mode=%d (edge=%d)\n", _calibration_mode, edge);

	switch(_calibration_mode){
		// Paper up and seek for some edge.
		case 1:
			ROLLERDRIVE_INFO("beep - _calibration_mode=1\n");
			beep(1, 200);

			_poster_cnt = 0;
			_poster_position = 0;
			_calibration_paper_mark = 0;
			_calibration_finished = false;
			_run_up(true, true);
			_calibration_mode = 2;
			break;

		// Find TOP long reflex paper mark (start position = beginning of the whole paper)
		case 2:
			if(edge == ROLLERDRIVE_EVENT_WHITE_PAPER_MARK){
				_calibration_mode = 3;
			} else {
				// todo poresit timeout
			}
			break;

		// Poster found
		case 3:
			if(edge == ROLLERDRIVE_EVENT_POSTER_MARK){
				_poster_cnt++;
				ROLLERDRIVE_INFO("Poster found (_poster_cnt = %d)\n", _poster_cnt);
			} else {
				// todo poresit timeout
			}

			if(edge == ROLLERDRIVE_EVENT_WHITE_PAPER_MARK){
				_calibration_mode = 4;

			}
			break;

		// Calibration finished
		case 4:
			ROLLERDRIVE_INFO("Calibration - posters counted (_poster_cnt = %d)\n", _poster_cnt);
			_stop_motors();
			ROLLERDRIVE_INFO("beep - _calibration_mode=4\n");
			beep(2, 200);

			Thread::wait(1000);
			_poster_position = _poster_cnt + 1;	// +
			_calibration_mode = 5;
			//_automatic_mode = ROLL_UP_AUTOMATIC_MODE_DOWN;		// Start automatic mode
			_calibration_ignore_white_mark = true;
			_automatic_ignore_white_mark = false;
			edge = ROLLERDRIVE_EVENT_NONE;
			break;

	// Go back to first poster
	case 5:


		if(_poster_position == 1){
			_stop_motors();
			Thread::wait(200);
			_run_up(true, true);
			Thread::wait(1900);
			_stop_motors();

			ROLLERDRIVE_INFO("Calibration finished - first poster achieved - poster #%d/%d\n", _poster_position, _poster_cnt);
			_calibration_mode = 0;
			_calibration_finished = true;
			break;
		}else {
			_run_down(true, true);
		}


		if(edge == ROLLERDRIVE_EVENT_POSTER_MARK){

			ROLLERDRIVE_DEBUG("Calibration - poster #%d/%d\n", _poster_position, _poster_cnt);
			_poster_position--;
		}
		break;
	}
}


void RollerDrive::_automatic_mode_function(void){
	// Exit function if calibration not finished
	if(_calibration_finished != true){
		return;
	}

	// ZAKOMENTOVANO
	// ZAKOMENTOVANO
	// ZAKOMENTOVANO
	// ZAKOMENTOVANO
	/*if(_poster_position == _set_poster_dst){
		return;
	}*/

	ROLLERDRIVE_DEBUG("AUTO: %s: %d, edge=%d, ignore c=%d/a=%d, poster=%d/%d\n",
			_automatic_mode == ROLL_UP_AUTOMATIC_MODE_DOWN ? "DOWN" : "UP",
			_automatic_mode, edge, _automatic_ignore_white_mark, _calibration_ignore_white_mark,
			_poster_position, _poster_cnt);

	if(_automatic_mode == ROLL_UP_AUTOMATIC_MODE_UP) {
		_run_up(true, true);
	}else {
		_run_down(true, true);
	}



	// Next poster mark found in DOWN DIRECTION
	if((edge == ROLLERDRIVE_EVENT_POSTER_MARK) && (_automatic_mode == ROLL_UP_AUTOMATIC_MODE_DOWN)){
		_automatic_ignore_white_mark = false;
		_calibration_ignore_white_mark = false;

		ROLLERDRIVE_TRACE("AUTO: stop - DOWN - prvni - xxxxxxxxxxx\n");
		Thread::wait(3400);
		_stop_motors();
		_poster_position--;
		ROLLERDRIVE_TRACE("AUTO: stop - DOWN - poster NOW #%d/%d\n", _poster_position, _poster_cnt);
		Thread::wait(3400);
	}


	// Next poster mark found in UP DIRECTION
	if((edge == ROLLERDRIVE_EVENT_POSTER_MARK) && (_automatic_mode == ROLL_UP_AUTOMATIC_MODE_UP)){
		_automatic_ignore_white_mark = false;
		_calibration_ignore_white_mark = false;

		Thread::wait(1050);
		_stop_motors();
		_poster_position++;
		ROLLERDRIVE_TRACE("AUTO: stop - UP - poster NOW #%d/%d\n", _poster_position, _poster_cnt);
		Thread::wait(4000);
	}


	// If poster mark reached at extreme position, reverse rolling direction
	if((edge == ROLLERDRIVE_EVENT_POSTER_MARK) && ((_poster_position == (_poster_cnt)) || (_poster_position == 1))){
		_change_dir = true;

		ROLLERDRIVE_INFO("AUTO: Rolling direction FLAG changed.\n");
		beep(1, 100);
	}

	// Change rolling direction (at the and of all posters)
	if(((edge == ROLLERDRIVE_EVENT_WHITE_PAPER_MARK) && (!_automatic_ignore_white_mark) && (!_calibration_ignore_white_mark)) || _change_dir){
		ROLLERDRIVE_INFO("AUTO: change direction (poster #%d/%d)\n", _poster_position, _poster_cnt);
		_calibration_ignore_white_mark = false;
		_automatic_ignore_white_mark = true;

		Thread::wait(200);
		_stop_motors();


		if(_automatic_mode == ROLL_UP_AUTOMATIC_MODE_UP){
			ROLLERDRIVE_TRACE("AUTO: change to DOWN\n");
			_automatic_mode = ROLL_UP_AUTOMATIC_MODE_DOWN;
			_edge_event_time_previos = 0;

			if(!_change_dir){
				_poster_position = _poster_cnt +1;
				ROLLERDRIVE_INFO("Increment _poster_position +1 (%d)\n", _poster_position);
			}

		}else{
			ROLLERDRIVE_TRACE("AUTO: change to UP\n");
			_automatic_mode = ROLL_UP_AUTOMATIC_MODE_UP;
			_edge_event_time_previos = 0;

		if(!_change_dir){
				_poster_position = 0;
				ROLLERDRIVE_INFO("AUTO: Set _poster_position to (%d)\n", _poster_position);
			}
		}
		_change_dir = false;
	}
}



void RollerDrive::_manual_mode_function(void){
	// Both motor units at one time?
	if(_rm_onoff->read()){
		if (_rm_up->read()){
			_run_up(true, true);
		} else if (_rm_down->read()){
			_run_down(true, true);
		} else{
			_stop_motors();
		}
	// One motor at this time
	}else{
		if (_rm_up->read()){
			_run_up(_rm_xxx->read(), !_rm_xxx->read());
		} else if (_rm_down->read()){
			_run_down(_rm_xxx->read(), !_rm_xxx->read());
		} else{
			_stop_motors();
		}
	}
}


void RollerDrive::_set_poster_mode_function(void){
	// Set poster mode
	if(_set_poster_mode == 1){
		// Reach the final poster? Turn this mode off
		if(_set_poster_dst == _poster_position){
			ROLLERDRIVE_INFO("POSTER: Final poster reached (%d)", _set_poster_dst);
			_set_poster_mode = 0;
			return;
		}

		if(_poster_position < _set_poster_dst){
			_automatic_mode = ROLL_UP_AUTOMATIC_MODE_UP;		// Start automatic mode
			_edge_event_time_previos = 0;
			ROLLERDRIVE_DEBUG("Set poster mode: AUTOMATIC_MODE_UP\n");
		} else{
			_automatic_mode = ROLL_UP_AUTOMATIC_MODE_DOWN;		// Start automatic mode
			_edge_event_time_previos = 0;
			ROLLERDRIVE_DEBUG("Set poster mode: AUTOMATIC_MODE_DOWN\n");
		}
	}
}


void RollerDrive::beep(uint8_t repeat, uint16_t period){
	for(uint8_t i = 0; i< repeat; i++){
		_piezo->write(0.5); //zapnout zvuk
		Thread::wait(period);
		_piezo->write(0); //vypnout zvuk
		Thread::wait(period);
	}
	ROLLERDRIVE_TRACE("BEEP END\n");
}

uint8_t RollerDrive::_proccess_time_edge(int32_t num){
	ROLLERDRIVE_DEBUG("_procces_time_edge: now=%dms, difference=%dms/\n", _timer->read_ms(), num);



	// Direction - down
	if((num > 62) && (num < 105)){	// 75ms pro originalni plakaty
		ROLLERDRIVE_INFO("Sensor on the poster mark.\n\n");
		printf("Sensor on the poster mark.\n\n");
		return ROLLERDRIVE_EVENT_POSTER_MARK;
	} else if((num > 105) && (num < 150)){
		ROLLERDRIVE_INFO("Sensor on top of the poster.\n\n");
		printf("Sensor on top of the poster.\n\n");
		return ROLLERDRIVE_EVENT_POSTER_TOP;
	} else if((num > 2600) && (num < 3200)){	// puvodne 2900ms horni hranice
		ROLLERDRIVE_INFO("Beginning of the top white paper mark.\n\n");
		printf("Beginning of the top white paper mark.\n\n");
		/*_piezo->write(0.5);
		Thread::wait(500);
		_piezo->write(0.0);*/
		return ROLLERDRIVE_EVENT_WHITE_PAPER_MARK;
	} else if((num > 4700) && (num < 5300)){
		ROLLERDRIVE_INFO("Next poster.\n\n");
		printf("Next poster.\n\n");
		return ROLLERDRIVE_EVENT_POSTER_NEXT;
	}

	return ROLLERDRIVE_EVENT_NONE;
}


uint8_t RollerDrive::set_poster(uint8_t num){


	if((_calibration_finished == true) && (_poster_cnt >= num) && (num >= 1)){
		_set_poster_dst = num;
		_set_poster_mode = 1;
		ROLLERDRIVE_INFO("Set_poster: %d (%d/%d)\n", _set_poster_dst, _poster_position, _poster_cnt);
	} else {
		ROLLERDRIVE_INFO("Set_poster: invalid input %d (%d/%d)\n", _poster_cnt, _poster_position, _poster_cnt);
	}
	return 0;
}


uint8_t RollerDrive::enable_automatic_mode(void){
	if(_poster_position < _poster_cnt){
		_automatic_mode = ROLL_UP_AUTOMATIC_MODE_UP;		// Start automatic mode
		_edge_event_time_previos = 0;
		ROLLERDRIVE_INFO("AUTO - start - from public function - UP\n");
	} else{
		_automatic_mode = ROLL_UP_AUTOMATIC_MODE_DOWN;		// Start automatic mode
		_edge_event_time_previos = 0;
		ROLLERDRIVE_INFO("AUTO - start - from public function - DOWN\n");
	}
	//_set_poster_mode = 0;
	return 0;
}



/**
 * Read state of the light sensor.
 * Sensor output is active in logic low (false value).
 */
void RollerDrive::_sens_light_read(void){
	uint8_t avg = 0;
	static uint8_t last = 0;

	// Read and save value
	_sens_light_array[_sens_light_cntr] = _sens_light->read() ? true : false;

	// Debug print
	if(last != _sens_light_array[_sens_light_cntr]){
		_edge_time_previos = _edge_time;
		_edge_time = _timer->read_ms();

		ROLLERDRIVE_DEBUG("Ticker: %d/%dms\n", _edge_time_previos, _edge_time);
		_thread->signal_set(0x01);
	}
	last = _sens_light_array[_sens_light_cntr];



	// Found average value
	for(uint8_t i = 0; i < ROLLERDRIVE_LIGHT_AVG; i++){
		avg += (uint8_t)(_sens_light_array[i]);
	}

	// Increment array position counter.
	_sens_light_cntr++;

	// If counter overflows, reset the counter.
	if(_sens_light_cntr >= ROLLERDRIVE_LIGHT_AVG){
		_sens_light_cntr = 0;
	}

	// Is sensor output active after filtering (average)? (active = logic low = false value)
	_sens_light_mark = (avg < (ROLLERDRIVE_LIGHT_AVG/2)) ? false : true;
}





/**
 * Debug function. Read and print all IOs.
 */
void RollerDrive::test_io(void){
	ROLLERDRIVE_ERROR("_rm_up =        %d\n", _rm_up->read());
	ROLLERDRIVE_ERROR("_rm_down =      %d\n", _rm_down->read());
	ROLLERDRIVE_ERROR("_rm_xxx =       %d\n", _rm_xxx->read());
	ROLLERDRIVE_ERROR("_rm_onoff =     %d\n", _rm_onoff->read());;
	ROLLERDRIVE_ERROR("_rm_connected = %d\n", _rm_connected->read());
	ROLLERDRIVE_ERROR("_rm_automan =   %d\n", _rm_automan->read());

	ROLLERDRIVE_ERROR("_sens_light =   %d\n\n", _sens_light->read());
}


/**
 * Stop poster moving (both drives stop)
 */
uint8_t RollerDrive::_stop_motors(void){
	*ul1 = 0; 	*ul2 = 1;	*ul3 = 0;

	// Turn off all relays -> stop all drives
	uint8_t tmp = _expander->set_value(0b0000);
	return tmp;
}


uint8_t RollerDrive::stop(void){
	_calibration_mode = 0;
	_set_poster_mode = 0;
	_automatic_mode = 0;

	return _stop_motors();
}

/**
 * Run poster up (possible to drive each motor separately)
 */
uint8_t RollerDrive::_run_up(bool top, bool bottom){
	*ul1 = 1; 	*ul2 = 0;	*ul3 = 0;

	// Prepare value and set all realys at one time
	uint8_t tmp = _expander->set_value((((1 << ROLLERDRIVE_TOP_RELAY_DIR) + (1 << ROLLERDRIVE_TOP_RELAY_RUN)) & (top ? 0xFF : 0x00)) +
			(((1 << ROLLERDRIVE_BOTTOM_RELAY_DIR) + (1 << ROLLERDRIVE_BOTTOM_RELAY_RUN)) & (bottom ? 0xFF : 0x00)));
	return tmp;
}

/**
 * Run poster down (possible to drive each motor separately)
 */
uint8_t RollerDrive::_run_down(bool top, bool bottom){
	*ul1 = 0; 	*ul2 = 0;	*ul3 = 1;

	// Prepare value and set all realys at one time
	uint8_t tmp = _expander->set_value((((0 << ROLLERDRIVE_TOP_RELAY_DIR) + (1 << ROLLERDRIVE_TOP_RELAY_RUN)) & (top ? 0xFF : 0x00)) +
			(((0 << ROLLERDRIVE_BOTTOM_RELAY_DIR) + (1 << ROLLERDRIVE_BOTTOM_RELAY_RUN)) & (bottom ? 0xFF : 0x00)));
	return tmp;
}

