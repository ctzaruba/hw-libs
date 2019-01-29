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

#include "mbed_events.h"
#include "EVSEPins.h"

enum {
	PP_STATE_DISCONNECT=1,
	PP_STATE_13A,
	PP_STATE_20A,
	PP_STATE_32A,
	PP_STATE_63A,
	PP_STATE_ERROR = -1
};

/*
enum{
	EVSE_STATE_VEHICLE_DISCONNECTED,
	EVSE_STATE_VEHICLE_CONNECTED,
	EVSE_STATE_CHARGING_NO_VENTILATION,
	EVSE_STATE_CHARGING_VENTILATION_REQ,
	EVSE_STATE_ERROR = -1
};
*/

/*
 * flow is following:
 * - start in EVSE_NOT_CHARGING - relay off, PP not connected, CP in A state (12 V DC)
 * - cable connected - PP gets into PP_STATE_xxA state
 * - vehicle connected - CP gets into B state (9 V DC)
 * - start_charging can be called without error now - starts PWM on CP due to current; EVSE is in EVSE_INITIATING_CHARGE state
 * - vehicle should detect PWM and get CP into C or D (3 or 6 V) state; other transit is not allowed => cancel_charging; evse switches on relay and get into EVSE_CHARGING state
 * - vehicle is being charged
 * - vehicle wants to stop charging: vehicle gets CP from C or D (3 or 6 V) state to B state (9 V) - unexpected transit => cancel_charging
 * - EVSE wants to stop charging by calling stop_charging: stops PWM and gets into EVSE_DEINITIATING_CHARGE state
 * - vehicle sets CP to B state and relay is switched off; if vehicle doesnt get into B state within 3 seconds, realay is switched off;  EVSE is now in state EVSE_NOT_CHARGING
 */
enum{
	EVSE_INITIATING_CHARGE,	//PP connected, CP in B state PWM mode
	EVSE_CHARGING,			//PP connected, CP in C or D state PWM mode
	EVSE_DEINITIATING_CHARGE,	//PP connected, CP in C or D state, DC mode
	EVSE_NOT_CHARGING
};

enum{
	CP_STATE_A,	//12 V
	CP_STATE_B,	//9 V
	CP_STATE_C,	//6 V
	CP_STATE_D,	//3 V
	CP_STATE_E	//< 1.5 V
};

#define ADC_FILTER_COEFF 0.9


class EvseController{
public:
	EvseController();

	/**
	 * Start charging process. CP should be in B state and PP should be connected.
	 * Starts PWM and waits fo vehicle to enter C or D state or timeout.
	 *
	 * @param current current in Amps to be set
	 *
	 * @return 0 on succsess, -1 when PP is not ready, -2 when CP is not ready, -3 when charging already in progress
	 */
	int start_charging(float current);

	/**
	 * Try to stop charging nicely.
	 * Stops PWM and waits for vehicle to enter B state or timeout.
	 *
	 *  @return 0 on success, -2 when CP is not ready, -3 when charging already in progress
	 */
	int stop_charging();

	/*
	 * Set max current. Limits current due to PP.
	 *
	 * @param current current in Amps to be set
	 *
	 * @return 0 on succsess, -1 when not charging
	 */
	int set_current(float current);

	/**
	 * Stops charging process ugly.
	 * Switches off PWM and relay immediately and enters EVSE_NOT_CHARGING state directly
	 */
	void cancel_charging();

	/**
	 * Chain inner queue to another one.
	 *
	 * @param p pointer to target queue
	 */
	void chain(EventQueue *p);

	/**
	 * Dispatch inner queue forever.
	 */
	void dispatch();

	/*
	 * Attach callback that is called when EVSE state is changed.
	 *
	 * @param func function pointer
	 */
	void attach_evse_state_cb(Callback<void(int8_t)> func);

	/**
	 * GEt actual PP state.
	 *
	 * @return actual PP state
	 */
	int8_t get_pp_state();

	/**
	 * GEt actual CP state.
	 *
	 * @return actual CP state
	 */
	int8_t get_cp_state();

	/**
	 * GEt actual EVSE state.
	 *
	 * @return actual EVSE state
	 */
	int8_t get_evse_state();

protected:
	PwmOut _pwm;
	MCP3002 _adc;
	DigitalOut _relay;
	int8_t _charging_state;

	int _p_start_timeout;	//start timeout evnet id
	int _p_stop_timeout;	//stop timeout event id

	EventQueue _queue;
	int8_t _pp_state = PP_STATE_DISCONNECT;
	int8_t _cp_state = CP_STATE_A;
	Callback<void(int8_t)> _evse_state_cb;

	//float _max_current;


	void _start_timeout();

	void _stop_timeout();

	void _change_evese_state(int8_t state);

	static float _duty_cycle_compensation(float duty);

	float _get_pp_max_current(int8_t state);

	float _get_charging_duty_cycle(float current);

	/*
	 * called when _pp_state is changed
	 * maps PP state to EVSE state
	 */
	void _pp_state_changed(int8_t state);

	/*
	 * called when _cp_state is changed
	 * maps CP state to EVSE state
	 */
	void _cp_state_changed(int8_t state);

	/*
	 * fucntion to proccess filtered ADC values
	 *
	 * ADC values are mapped to PP and CP states and filtered again
	 *
	 * if those values are changed,  _pp_state_changed or _cp_state_changed is called
	 */
	void _process_adc(float ch0,float ch1);

	/*
	 * ADC update function - should be periodically called
	 *
	 * reads values from _adc and filter them
	 *
	 * after 10 values, filtered value is sent to be processed
	 */
	void _adc_update();
};



#endif /* EVSECONTROLLER_H_ */
