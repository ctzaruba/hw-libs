/*
 * EvseController.cpp
 *
 *  Created on: 29. 1. 2019
 *      Author: martin
 */
#include "EvseController.h"
#include "byzance_debug.h"

constexpr bool EvseController_DEBUGGING = true;
constexpr DebugLevel_t EvseController_DEBUGGING_LEVEL = DEBUG_LEVEL_TRACE;
REGISTER_DEBUG(EvseController);

EvseController::EvseController():_pwm(M_CP_PWM),
	_adc(M_SPI_MOSI, M_SPI_MISO, M_SPI_CLK, M_ADC_CS),
	_relay(M_RELAY_OUT)
{
	_pwm.period(0.001);
	_pwm.write(1.0);	//todo: change to 1.0

	_queue.call_every(10,callback(this,&EvseController::_adc_update));
	_charging_state = EVSE_NOT_CHARGING;
}

int EvseController::start_charging(float current){
	if(_charging_state != EVSE_NOT_CHARGING){
		__ERROR("already charging\n");
		return -3;
	}
	if(_pp_state == PP_STATE_DISCONNECT || _pp_state == PP_STATE_ERROR){
		__ERROR("pp not ready\n");
		return -1;	//pp not ready
	}
	if(_cp_state != CP_STATE_B){
		__ERROR("cp not ready\n");
		return -2;	//cp not ready
	}
	_change_evese_state(EVSE_INITIATING_CHARGE);//_charging_state = EVSE_INITIATING_CHARGE;

	float max_current = _get_pp_max_current(_pp_state);
	if(max_current > current){
		max_current = current;
	}else{
		__INFO("required current is higher than cable capacity\n");
	}
	__INFO("setting pwm max current %f\n",max_current);
	_pwm = _get_charging_duty_cycle(max_current);
	_p_start_timeout = _queue.call_in(30000,callback(this,&EvseController::_start_timeout));
	__WARNING("initiating charging - waiting for CP to change or timeout\n");
	return 0;
}

int EvseController::stop_charging(){
	if(_charging_state == EVSE_DEINITIATING_CHARGE || _charging_state == EVSE_NOT_CHARGING){
		__ERROR("cant stop charging - already not charging\n");
		return -3;
	}
	if(_cp_state != CP_STATE_C && _cp_state != CP_STATE_D){
		__ERROR("cant stop charging - cp in wrong state\n");
		return -2;	//cp not ready
	}
	_change_evese_state(EVSE_DEINITIATING_CHARGE);//_charging_state = EVSE_DEINITIATING_CHARGE;
	_p_stop_timeout = _queue.call_in(3000,callback(this,&EvseController::_stop_timeout));

	_pwm = 1.0;
	__WARNING("deinitiating charging - waiting for CP to change or timeout\n");
	return 0;
}

int EvseController::set_current(float current){
	if(_charging_state != EVSE_CHARGING){
		__ERROR("setting current while not charging\n");
		return -1;
	}

	//get cable capacity
	float max_current = _get_pp_max_current(_pp_state);
	if(max_current > current){	//if cable capacity is higher - required current can be set
		max_current = current;
	}else{
		__INFO("required current is higher than cable capacity\n");
	}
	__INFO("setting pwm max current %f\n",max_current);
	_pwm = _get_charging_duty_cycle(max_current);	//set duty cycle due to current

	return 0;
}

void EvseController::cancel_charging(){
	__WARNING("canceling charging\n");
	if(_p_start_timeout){
		__TRACE("canceling start timeout");
		_p_start_timeout = NULL;
		_queue.cancel(_p_start_timeout);
	}
	if(_p_stop_timeout){
		__TRACE("canceling stop timeout\n");
		_p_stop_timeout = NULL;
		_queue.cancel(_p_stop_timeout);
	}
	_change_evese_state(EVSE_NOT_CHARGING);//_charging_state = EVSE_NOT_CHARGING;
	_pwm = 1;
	_relay = 0;
}

void EvseController::chain(EventQueue *p){
	_queue.chain(p);
}

void EvseController::dispatch(){
	_queue.dispatch_forever();
}

void EvseController::attach_evse_state_cb(Callback<void(int8_t)> func){
	__TRACE("attaching evse state callback\n");
	_evse_state_cb = func;
}

int8_t EvseController::get_pp_state(){
	return _pp_state;
}

int8_t EvseController::get_cp_state(){
	return _cp_state;
}

int8_t EvseController::get_evse_state(){
	return _charging_state;
}

void EvseController::_start_timeout(){
	__ERROR("vehicle init timeout\n");
	_p_start_timeout = NULL;
	cancel_charging();
}

void EvseController::_stop_timeout(){
	__ERROR("vehicle deinit timeout\n");
	_p_stop_timeout = NULL;
	cancel_charging();
}

void EvseController::_change_evese_state(int8_t state){
	__INFO("changing EVSE state from %d to %d\n",_charging_state, state);
	_charging_state = state;
	if(_evse_state_cb){
		_evse_state_cb.call(_charging_state);
	}
}

float EvseController::_duty_cycle_compensation(float duty){
	if(duty < 0.01){
		duty = 0.01;
	}
	return 0.002152781734724*pow(duty,-1.084)+1.0;

}

float EvseController::_get_pp_max_current(int8_t state){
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

float EvseController::_get_charging_duty_cycle(float current){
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

void EvseController::_pp_state_changed(int8_t state){
	__TRACE("pp state changed %d\n",state);
	_pp_state = state;
	if(_charging_state != EVSE_NOT_CHARGING){
		__ERROR("error - pp changed during charging\n");
		cancel_charging();
	}
}

/*
 * called when _cp_state is changed
 * maps CP state to EVSE state
 */
void EvseController::_cp_state_changed(int8_t state){
	__INFO("changing cp state to %d\n",state);

	if((_charging_state == EVSE_INITIATING_CHARGE) && (state == CP_STATE_C || state == CP_STATE_D)){
		__INFO("vehicle initiated successfully\n");
		_p_start_timeout = NULL;
		_queue.cancel(_p_start_timeout);
		_change_evese_state(EVSE_CHARGING);//_charging_state = EVSE_CHARGING;
		_relay = 1;
	}else if(_charging_state == EVSE_DEINITIATING_CHARGE && state == CP_STATE_B){
		__INFO("deinit successfully done\n");
		_p_stop_timeout = NULL;
		_queue.cancel(_p_stop_timeout);
		_change_evese_state(EVSE_NOT_CHARGING);//_charging_state = EVSE_NOT_CHARGING;
		_relay = 0;
	}else if(_charging_state == EVSE_CHARGING){
		//is charging and transit not expected
		__WARNING("CP transit from %d to %d during charging\n",_cp_state,state);
		cancel_charging();
	}
	_cp_state = state;

}

void EvseController::_process_adc(float ch0,float ch1){
	//process channel 1 - PP pin
	float r2 = ch1/(1-ch1)*470.0;	//calculate connected resistance
	static int8_t pp_state_1 = PP_STATE_DISCONNECT;
	static ModusFilter pp_filter(PP_STATE_DISCONNECT, 0.75);
	int8_t pp_state;
	//map r2 to PP state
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
	//map measured voltage to CP state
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

void EvseController::_adc_update(){
	//get channels
	float ch0 = _adc.get_channel(0);
	float ch1 = _adc.get_channel(1);

	//filtered values declaration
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
