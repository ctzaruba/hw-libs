/*
 * EvseController.h
 *
 *  Created on: 14. 11. 2018
 *      Author: martin
 */

#ifndef EVSECONTROLLER_H_
#define EVSECONTROLLER_H_

#include "MCP3002.h"
#include "DRV8870.h"
#include "ModusFilter.h"
#include "SocketLocker.h"
#include "mbed_events.h"

enum {
	PP_STATE_DISCONNECT=1,
	PP_STATE_13A,
	PP_STATE_20A,
	PP_STATE_32A,
	PP_STATE_63A,
	PP_STATE_ERROR = -1
};

enum{
	EVSE_STATE_VEHICLE_DISCONNECTED,
	EVSE_STATE_VEHICLE_CONNECTED,
	EVSE_STATE_CHARGING_NO_VENTILATION,
	EVSE_STATE_CHARGING_VENTILATION_REQ,
	EVSE_STATE_ERROR = -1
};

enum{
	CP_STATE_A,
	CP_STATE_B,
	CP_STATE_C,
	CP_STATE_D,
	CP_STATE_E
};

#define ADC_FILTER_COEFF 0.9

#define M_EM_DIR 	Y11
#define M_EM_TXD 	Y10
#define M_EM_EXD 	Y09

#define M_CP_PWM 	Y08

#define M_MOTOR_IN1 Y07
#define M_MOTOR_IN2 Y06
#define M_LOCK 		Y05

#define GFCI_OUT 	Y02
#define M_RELAY_OUT Y19

#define M_ADC_CS 	Y18
#define M_ADC_MISO 	Y17
#define M_ADC_MOSI 	Y16
#define M_ADC_CLK 	Y15

class EvseController{
public:
	EvseController():_pwm(M_CP_PWM),
	_adc(M_ADC_MOSI, M_ADC_MISO, M_ADC_CLK, M_ADC_CS),
	_relay(M_RELAY_OUT),
	_cancel_button(USR),
	 _lock(M_MOTOR_IN1,M_MOTOR_IN2,M_LOCK){
		_pwm.period(0.001);
		_pwm.write(1.0);	//todo: change to 1.0
		_queue.call_every(50, callback(this,&EvseController::_button_check));
		_lock.attach_state_changed_cb(_queue.event(callback(this,&EvseController::_locker_cb)));
		_queue.call_every(10,callback(this,&EvseController::_adc_update));
		_max_current = 16.0; 	//default charging current

	}
/*
	float test_adc_pwm(float value){
		_pwm.write(value);
		ThisThread::sleep_for(500);
		return _adc.get_channel(0);
	}
*/
	void set_max_current(float current){
		if(_evse_state != EVSE_STATE_VEHICLE_DISCONNECTED && _evse_state != EVSE_STATE_ERROR){
			printf("changing max current during charging\n");
			//no error and vehicle connected
			//set pwm period
			float max_current = _get_pp_max_current(_pp_state);
			if(max_current > current){
				//current not is higher than cable capacity
				printf("current is too high ");
				max_current = current;
			}
			printf("setting pwm max current %f\n",max_current);
			_pwm = _get_charging_duty_cycle(max_current);
		}
		_max_current = current;
	}
	void dispatch(){
		_queue.dispatch_forever();
	}

protected:
	PwmOut _pwm;
	MCP3002 _adc;
	DigitalOut _relay;
	DigitalIn _cancel_button;
	SocketLocker _lock;
	EventQueue _queue;
	int8_t _pp_state = PP_STATE_DISCONNECT;
	int8_t _cp_state = CP_STATE_A;
	int8_t _evse_state = EVSE_STATE_VEHICLE_DISCONNECTED;

	float _max_current;


	static float _duty_cycle_compensation(float duty){
		if(duty < 0.01){
			duty = 0.01;
		}
		return 0.002152781734724*pow(duty,-1.084)+1.0;

	}


	float _get_pp_max_current(int8_t state){
		switch(state){
		case PP_STATE_13A:
			return 13.0;
			break;

		case PP_STATE_20A:
			return 20.0;
			break;

		case PP_STATE_32A:
			return 32.0;
			break;

		case PP_STATE_63A:
			return 63.0;
			break;

		default:
			return 0.0;
		}
		return  0.0;
	}

	float _get_charging_duty_cycle(float current){
		if(current < 6.0){
			return 0.05;
		}else if(current <= 52.526){
			return current/60.0;
		}else if(current <= 80.0){
			return current/250.0+0.64;
		}else{
			return 0.96;
		}
	}

	/*
	 * setup _evse_state, locker, pwm and relay due to state
	 * this is the only place where these variables can be changed
	 */
	void _evse_enter_state(int8_t state){
		switch(state){
		case EVSE_STATE_VEHICLE_DISCONNECTED:
			_lock.unlock();
			_pwm = 1.0; //todo: should be 1
			_relay = 0;
			break;
		case EVSE_STATE_VEHICLE_CONNECTED:{
			_lock.lock();
			//set pwm period
			float max_current = _get_pp_max_current(_pp_state);
			if(max_current > _max_current){
				//current not is higher than cable capacity
				printf("_max current can be set ");
				max_current = _max_current;
			}
			printf("setting max current %f\n",max_current);
			_pwm = _get_charging_duty_cycle(max_current);
			_relay = 0;
		}
			break;
		case EVSE_STATE_CHARGING_NO_VENTILATION:
		case EVSE_STATE_CHARGING_VENTILATION_REQ:
			_lock.lock();
			_pwm = 1.0; 		//should be set by state B
			_relay = 1;		//todo: switch on after lock complete
			break;
		case EVSE_STATE_ERROR:
			break;
		}
		_evse_state = state;
	}


	/*
	 * called when somebody wants to change EVSE state
	 * checks conditions if EVSE can enter to the state (previous and expected EVSE state, _pp_state and _cp_state)
	 * if expected state can be reached, calls _evse_enter_state
	 */
	void _evse_state_changed(int8_t state){
		printf("requesting to change EVSE state from %d to %d\n",_evse_state,state);
		printf("_pp_state=%d _cp_state=%d\n",_pp_state,_cp_state);

		switch(state){
		case EVSE_STATE_VEHICLE_DISCONNECTED:
			_evse_enter_state(state);
			break;
		case EVSE_STATE_VEHICLE_CONNECTED:
			if(_evse_state == EVSE_STATE_VEHICLE_DISCONNECTED){
				//if getting from EVSE_STATE_VEHICLE_DISCONNECTED to EVSE_STATE_VEHICLE_CONNECTED
				if(_pp_state != PP_STATE_DISCONNECT && _pp_state != PP_STATE_ERROR && _cp_state == CP_STATE_B){
					//enter to this state only if PP and CP is connected
					printf("PP and CP ready - entering EVSE_STATE_VEHICLE_CONNECTED\n");
					_evse_enter_state(state);
				}else{
					printf("PP or CP not ready yet\n");
				}
			}else if(_evse_state == EVSE_STATE_CHARGING_NO_VENTILATION || _evse_state == EVSE_STATE_CHARGING_VENTILATION_REQ){
				printf("getting back to EVSE_STATE_VEHICLE_CONNECTED\n");
				_evse_enter_state(state);
			}else{
				printf("unexpected transit\n");
			}
			break;
		case EVSE_STATE_CHARGING_NO_VENTILATION:
		case EVSE_STATE_CHARGING_VENTILATION_REQ:
			if(_evse_state != EVSE_STATE_VEHICLE_DISCONNECTED){
				printf("getting to state EVSE_STATE_CHARGING_NO_VENTILATION or EVSE_STATE_CHARGING_VENTILATION_REQ\n");
				_evse_enter_state(state);
			}
			break;
		case EVSE_STATE_ERROR:
		default:
			_evse_enter_state(state);
			break;
		}


	}

	/*
	 * called when _pp_state is changed
	 * maps PP state to EVSE state
	 */
	void _pp_state_changed(int8_t state){
		printf("pp state changed %d\n",state);
		_pp_state = state;
		if(state == PP_STATE_DISCONNECT){
			_queue.call(callback(this,&EvseController::_evse_state_changed),EVSE_STATE_VEHICLE_DISCONNECTED);
		}else if(state == PP_STATE_ERROR){
			_queue.call(callback(this,&EvseController::_evse_state_changed),EVSE_STATE_ERROR);
		}else{	//states 13-63A
			_queue.call(callback(this,&EvseController::_evse_state_changed),EVSE_STATE_VEHICLE_CONNECTED);
		}


	}

	/*
	 * called when _cp_state is changed
	 * maps CP state to EVSE state
	 */
	void _cp_state_changed(int8_t state){
		printf("changing cp state to %d\n",state);
		switch(state){
		case CP_STATE_A:
			_queue.call(callback(this,&EvseController::_evse_state_changed),EVSE_STATE_VEHICLE_DISCONNECTED);
			break;
		case CP_STATE_B:
			_queue.call(callback(this,&EvseController::_evse_state_changed),EVSE_STATE_VEHICLE_CONNECTED);
			break;
		case CP_STATE_C:
			_queue.call(callback(this,&EvseController::_evse_state_changed),EVSE_STATE_CHARGING_NO_VENTILATION);
			break;
		case CP_STATE_D:
			_queue.call(callback(this,&EvseController::_evse_state_changed),EVSE_STATE_CHARGING_VENTILATION_REQ);
			break;
		case CP_STATE_E:
			_queue.call(callback(this,&EvseController::_evse_state_changed),EVSE_STATE_ERROR);
			break;
		}
		_cp_state = state;

	}

	/*
	 * fucntion to proccess filtered ADC values
	 *
	 * ADC values are mapped to PP and CP states and filtered again
	 *
	 * if those values are changed,  _pp_state_changed or _cp_state_changed is called
	 */
	void _process_adc(float ch0,float ch1){
		//process channel 1 - PP pin
		float r2 = ch1/(1-ch1)*470.0;
		static int8_t pp_state_1 = PP_STATE_DISCONNECT;
		static ModusFilter pp_filter(PP_STATE_DISCONNECT, 0.75);
		int8_t pp_state;
		if(isinf(r2) || r2 > 2200){
			pp_state = PP_STATE_DISCONNECT;
			//printf("cable is not connected - can supply 0 A\n");
		}else if(r2 > 1000){
			pp_state = PP_STATE_13A;
			//printf("cable carrying capacity is 13 A\n");
		}else if(r2 > 330){
			pp_state = PP_STATE_20A;
			//printf("cable carrying capacity is 20 A\n");
		}else if(r2 > 150){
			pp_state = PP_STATE_32A;
			//printf("cable carrying capacity is 32 A\n");
		}else if(r2 > 75){
			pp_state = PP_STATE_63A;
			//printf("cable carrying capacity is 63 A\n");
		}else{
			pp_state = PP_STATE_ERROR;
			//printf("PP signal error (shorted)\n");
		}
		pp_filter.add(pp_state);
		pp_state = pp_filter.get();
		if(pp_state != pp_state_1){
			_pp_state_changed(pp_state);
		}
		pp_state_1 = pp_state;


		//process channel 2 - CP pin
		static int8_t cp_state_1 = CP_STATE_A;
		static ModusFilter cp_filter(CP_STATE_A, 0.75);
		int8_t cp_state;
		//printf("adc val is %f\n",ch0);
		float voltage = _duty_cycle_compensation(_pwm.read())*ch0*12.781;
		printf("voltage is %f ch0 = %f\n",voltage,ch0);
		if(voltage > 10.5){
			cp_state = CP_STATE_A;
		}else if(voltage > 7.5){
			cp_state = CP_STATE_B;
		}else if(voltage > 4.5){
			cp_state = CP_STATE_C;
		}else if(voltage > 1.5){
			cp_state = CP_STATE_D;
		}else{
			cp_state = CP_STATE_E;
		}

		cp_filter.add(cp_state);
		cp_state = cp_filter.get();
		if(cp_state != cp_state_1){
			_cp_state_changed(cp_state);
		}
		cp_state_1 = cp_state;

	}

	/*
	 * ADC update function - should be periodically called
	 *
	 * reads values from _adc and filter them
	 *
	 * after 10 values, filtered value is sent to be processed
	 */
	void _adc_update(){
		//get channels
		float ch0 = _adc.get_channel(0);
		float ch1 = _adc.get_channel(1);

		//filtered values
		static float ch0_1 = ch0;
		static float ch1_1 = ch1;


		//filter
		ch0_1 = ch0*ADC_FILTER_COEFF + (1-ADC_FILTER_COEFF)*ch0_1;
		ch1_1 = ch1*ADC_FILTER_COEFF + (1-ADC_FILTER_COEFF)*ch1_1;

		static int counter = 0;
		counter++;
		if(counter >= 10){
			counter = 0;
			_queue.call(callback(this,&EvseController::_process_adc),ch0_1,ch1_1);
		}
	}

	void _locker_unlock_wrap(){
		_lock.unlock();
	}

	void _locker_cb(int8_t state){
		printf("locker is in state %d\n",state);
		return;
		if(state == LOCKER_STATE_LOCKED){
			if(_cp_state == CP_STATE_D){
				_queue.call(callback(this,&EvseController::_evse_state_changed),EVSE_STATE_CHARGING_VENTILATION_REQ);
			}else{
				_queue.call(callback(this,&EvseController::_evse_state_changed),EVSE_STATE_CHARGING_NO_VENTILATION);
			}

		}
		if(state == LOCKER_STATE_UNLOCK_FAIL){
			_queue.call_in(2000,callback(this,&EvseController::_locker_unlock_wrap));
		}
	}
	void _cancel_event(){
		_relay = 0;
		_queue.call_in(1000,callback(this,&EvseController::_locker_unlock_wrap));
	}

	void _button_check(){
		static bool last = 0;
		bool now = _cancel_button.read();
		if(last == 1){
			if(last != now){
				printf("now released\n");
				_queue.call(callback(this,&EvseController::_cancel_event));
			}
		}
		last = now;
	}
};



#endif /* EVSECONTROLLER_H_ */
