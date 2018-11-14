#include "byzance.h"
#include "MCP3002.h"
#include "DRV8870.h"
#include "SocketLocker.h"

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

uint32_t tmp32 = 0;

/*
 * Prototyp, který bude vybírat, kam se konzole vypisuje
 */
void to_computer(const char* format, ...);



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


PwmOut pwm(M_CP_PWM);
MCP3002 adc(M_ADC_MOSI, M_ADC_MISO, M_ADC_CLK, M_ADC_CS);
DigitalOut relay(M_RELAY_OUT);
DigitalIn _cancel_button(USR);
SocketLocker lock(M_MOTOR_IN1,M_MOTOR_IN2,M_LOCK);


// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
void pre_init(){

	#if BYZANCE_OVER_USB
		ByzanceLogger::init(&usb);
	#else
		ByzanceLogger::init(&pc);
		pc.baud(115200);
	#endif

	ByzanceLogger::set_level(DEBUG_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);
}

void init(){
	pwm.period(0.001);
	pwm.write(0.5);
}
#include "mbed_events.h"

EventQueue queue;


#define ADC_FILTER_COEFF 0.9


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

int8_t _pp_state = PP_STATE_DISCONNECT;
int8_t _cp_state = CP_STATE_A;
int8_t _evse_state = EVSE_STATE_VEHICLE_DISCONNECTED;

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

void evse_enter_state(int8_t state){
	switch(state){
	case EVSE_STATE_VEHICLE_DISCONNECTED:
		lock.unlock();
		pwm = 0.5; //todo: should be 1
		relay = 0;
		break;
	case EVSE_STATE_VEHICLE_CONNECTED:
		lock.lock();
		pwm = 0.5; //todo: should set to max vale due to value from blocko and cable carrying capacity and done after successfully locked
		relay = 0;
		break;
	case EVSE_STATE_CHARGING_NO_VENTILATION:
	case EVSE_STATE_CHARGING_VENTILATION_REQ:
		lock.lock();
		pwm = 0.5; 		//should be set by state B
		relay = 1;		//todo: switch on after lock complete
		break;
	case EVSE_STATE_ERROR:
		break;
	}
	_evse_state = state;
}

void evse_state_changed(int8_t state){
	printf("requesting to change EVSE state from %d to %d\n",_evse_state,state);
	printf("_pp_state=%d _cp_state=%d\n",_pp_state,_cp_state);

	switch(state){
	case EVSE_STATE_VEHICLE_DISCONNECTED:
		evse_enter_state(state);
		break;
	case EVSE_STATE_VEHICLE_CONNECTED:
		if(_evse_state == EVSE_STATE_VEHICLE_DISCONNECTED){
			//if getting from EVSE_STATE_VEHICLE_DISCONNECTED to EVSE_STATE_VEHICLE_CONNECTED
			if(_pp_state != PP_STATE_DISCONNECT && _pp_state != PP_STATE_ERROR && _cp_state == CP_STATE_B){
				//enter to this state only if PP and CP is connected
				printf("PP and CP ready - entering EVSE_STATE_VEHICLE_CONNECTED\n");
				evse_enter_state(state);
			}else{
				printf("PP or CP not ready yet\n");
			}
		}else if(_evse_state == EVSE_STATE_CHARGING_NO_VENTILATION || _evse_state == EVSE_STATE_CHARGING_VENTILATION_REQ){
			printf("getting back to EVSE_STATE_VEHICLE_CONNECTED\n");
			evse_enter_state(state);
		}else{
			printf("unexpected transit\n");
		}
		break;
	case EVSE_STATE_CHARGING_NO_VENTILATION:
	case EVSE_STATE_CHARGING_VENTILATION_REQ:
		if(_evse_state != EVSE_STATE_VEHICLE_DISCONNECTED){
			printf("getting to state EVSE_STATE_CHARGING_NO_VENTILATION or EVSE_STATE_CHARGING_VENTILATION_REQ\n");
			evse_enter_state(state);
		}
		break;
	case EVSE_STATE_ERROR:
	default:
		evse_enter_state(state);
		break;
	}


}

void pp_state_changed(int8_t state){
	printf("pp state changed %d\n",state);
	_pp_state = state;
	if(state == PP_STATE_DISCONNECT){
		queue.call(evse_state_changed,EVSE_STATE_VEHICLE_DISCONNECTED);
	}else if(state == PP_STATE_ERROR){
		queue.call(evse_state_changed,EVSE_STATE_ERROR);
	}else{	//states 13-63A
		queue.call(evse_state_changed,EVSE_STATE_VEHICLE_CONNECTED);
	}


}

void cp_state_changed(int8_t state){
	printf("changing cp state to %d\n",state);
	switch(state){
	case CP_STATE_A:
		queue.call(evse_state_changed,EVSE_STATE_VEHICLE_DISCONNECTED);
		break;
	case CP_STATE_B:
		queue.call(evse_state_changed,EVSE_STATE_VEHICLE_CONNECTED);
		break;
	case CP_STATE_C:
		queue.call(evse_state_changed,EVSE_STATE_CHARGING_NO_VENTILATION);
		break;
	case CP_STATE_D:
		queue.call(evse_state_changed,EVSE_STATE_CHARGING_VENTILATION_REQ);
		break;
	case CP_STATE_E:
		queue.call(evse_state_changed,EVSE_STATE_ERROR);
		break;
	}
	_cp_state = state;

}

void process_adc(float ch0,float ch1){
	//process channel 1 - PP pin
	float r2 = ch1/(1-ch1)*470.0;
	static int8_t pp_state_1 = PP_STATE_DISCONNECT;
	int8_t pp_state;
	if(isinf(r2) || r2 > 2200){
		pp_state = PP_STATE_DISCONNECT;
		//printf("cable is not connected can supply 0 A\n");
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

	if(pp_state != pp_state_1){
		pp_state_changed(pp_state);
	}
	pp_state_1 = pp_state;


	//process channel 2 - CP pin
	static int8_t cp_state_1 = CP_STATE_A;
	int8_t cp_state;
	//printf("adc val is %f\n",ch0);
	float voltage = 18.826*ch0 - 0.201;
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

	if(cp_state != cp_state_1){
		cp_state_changed(cp_state);
	}
	cp_state_1 = cp_state;

}

void adc_update(){
	//get channels
	float ch0 = adc.get_channel(0);
	float ch1 = adc.get_channel(1);

	//filtered values
	static float ch0_1 = ch0;
	static float ch1_1 = ch1;


	//filter
	ch0_1 = ch0*ADC_FILTER_COEFF + (1-ADC_FILTER_COEFF)*ch0_1;
	ch1_1 = ch1*ADC_FILTER_COEFF + (1-ADC_FILTER_COEFF)*ch1_1;

	static int counter = 0;
	counter++;
	if(counter >= 30){
		counter = 0;
		queue.call(process_adc,ch0_1,ch1_1);
	}
}

void _locker_unlock_wrap(){
	lock.unlock();
}

void _locker_cb(int8_t state){
	printf("locker is in state %d\n",state);
	return;
	if(state == LOCKER_STATE_LOCKED){
		if(_cp_state == CP_STATE_D){
			queue.call(evse_state_changed,EVSE_STATE_CHARGING_VENTILATION_REQ);
		}else{
			queue.call(evse_state_changed,EVSE_STATE_CHARGING_NO_VENTILATION);
		}

	}
	if(state == LOCKER_STATE_UNLOCK_FAIL){
		queue.call_in(2000,_locker_unlock_wrap);
	}
}

void test_locker(){
	static bool i = 0;
	if(i){
		printf("locking\n");
		lock.lock();
		i=0;
	}else{
		printf("unlocking\n");
		lock.unlock();
		i=1;
	}
}

void _cancel_event(){
	relay = 0;
	queue.call_in(1000,_locker_unlock_wrap);
}

void _button_check(){
	static bool last = 0;
	bool now = _cancel_button.read();
	if(last == 1){
		if(last != now){
			printf("now released\n");
			queue.call(_cancel_event);
		}
	}
	last = now;
}

void loop(){
	//_cancel_button.mode(PullUp);
	//_cancel_button.rise(queue.event(_cancel_event));
	queue.call_every(50,_button_check);
	lock.attach_state_changed_cb(queue.event(_locker_cb));
	//queue.call_every(5000,test_locker);
	queue.call_every(100,adc_update);
	queue.dispatch_forever();
	/*
	#if BYZANCE_OVER_USB
		to_computer("running over USB\n");
	#else
		to_computer("running over SERIAL\n");
	#endif

	to_computer("ip=%s\n", Byzance::get_ip_address());

	Byzance::get_uptime(&tmp32);
	to_computer("uptime=%d\n", tmp32);
	float a = adc.get_channel(1);;
	printf("r2 = %f\n",a/(1-a)*470.0);
	relay = !relay;

	static char state=0;



	switch(state){
	case 0:
		lock.run_clockwise();
		break;
	case 1:
		lock.run_anticlockwise();
		break;
	case 2:
		lock.disable();
		break;
	case 3:
		lock.break_motor();
		break;
	}
	state++;
	if(state >= 4){
		state=0;
	}

	Thread::wait(2000);*/
}

void to_computer(const char* format, ...){

	char buffer[256];

	va_list arg;
	va_start (arg, format);
	vsnprintf(buffer, 256, format, arg);
	va_end (arg);

	#if BYZANCE_OVER_USB
		usb.printf(buffer);
	#else
		pc.printf(buffer);
	#endif

}



