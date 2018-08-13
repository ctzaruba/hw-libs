#include "byzance.h"
#include "EM1300.h"
#include "EC310.h"
#include "RMController.h"¨
#include "MotorsManager.h"
#include "EM1300.h"
#include "PosterManager.h"
//EM1300 br(X11,X09,115200);



#define RM_ONOFF Y19
#define RM_DOWN Y18
#define RM_UP Y17
#define RM_MAN Y16
#define RM_CONN Y15
#define RM_XX Y22

MotorsManager mm1;
MotorsManager mm2;
PosterManager pm;
DigitalIn but(USR);

PwmOut piezo(Y26);


RMController rm(RM_ONOFF, RM_DOWN, RM_UP, RM_MAN, RM_CONN, RM_XX);

EM1300 *br;

Timer br_timer;

DigitalOut relay(X01);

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

EventQueue evt;
Timer radius_compensation;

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

void calibrate_wrap(){
	pm.calibrate();
}

bool running_direction;
bool running;
bool poster_changing = true;
static uint8_t poster_no = 2;

/*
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
	evt.call_in(10000,poster_changer);
}

void start_poster_change(){
	printf("cali done!!!\n");
	poster_changing = true;
	poster_no = 2;
	evt.call_in(10000,poster_changer);
}
*/
void button_pushed(uint8_t but){
	to_computer("released button %d\n",but);
	switch(but){
	case RMControllerONOFF:
		printf("using mm for mm1\n");
		pm.unlock_mm();
		mm1.lock();
		poster_changing = false;
	break;

	case RMControllerDOWN:
		to_computer("running motors down\n");
		if(!rm.get_state(RMControllerONOFF)){
			mm1.run_down(50.0);
		}else{
			pm.poster_down();
		}
	break;

	case RMControllerUP:
		if(!rm.get_state(RMControllerONOFF)){
			mm1.run_up(50.0);
		}else{
			pm.poster_up();
		}
		to_computer("running up\n");
	break;

	case RMControllerMAN:
	break;

	case RMControllerXX:
	break;
	default:
		to_computer("unknown button\n");
	}

}

void button_released(uint8_t but){
	to_computer("released button %d\n",but);
	switch(but){
	case RMControllerONOFF:
		printf("using mm for pm\n");
		mm1.unlock();
		pm.lock_mm();
		poster_changing = true;
		evt.call(calibrate_wrap);
	break;

	case RMControllerDOWN:
	case RMControllerUP:
		if(!rm.get_state(RMControllerONOFF)){
			to_computer("stopping motors\n");
			mm1.stop();//evt.call(stop_motors_event);
		}

	break;

	case RMControllerMAN:
		mm1.emergency_stop();
	break;

	case RMControllerXX:

	break;

	default:
		to_computer("unknown button\n");
	}

}

float top_speed;

const 	float dia_average = 65.0;			//60 mm
const 	float dia_comp_coeff = 0.0011;	//1.9 mm/s = 0.0019 mm/ms
		float w2 = 40.0;					//bottom motor speed
const	float w1 = 40.0;
		float d2 = 65.0;
		float d1 = 65.0;
const 	float b = 0.0000274;

static int poster_cnt = 0;

void piezo_stop(){
	piezo.write(0.0);
}

void new_bc(){
	br_timer.stop();
	int time_from_last = br_timer.read_ms();
	to_computer("new barcode in %d ms\n",time_from_last);
	br_timer.reset();
	br_timer.start();
	barcode_t* rec = br->get_next();
	static barcode_t last;
	if(*rec == last){

	}else{
		piezo.write(0.5);
		evt.call_in(100,piezo_stop);
	}
	memcpy(&last,rec,sizeof(last));
	to_computer("bc ptr %p len %d: ",rec,rec->len);
	for(uint8_t i = 0; i < rec->len; i++){
		to_computer("%c",rec->code[i]);
	}
	to_computer("\n");
	if(rec != NULL && EM1300::ean8_checksum(rec)){
		pm.barcode_received_cb(rec);


		/*
		if(strcmp(rec->code,bot_stop_bc) == 0){
			if(mm1.is_running_up()){
				d2 = 59.0;
				mm1.stop();
			}
			to_computer("bot stop\n");
		}else if(strcmp(rec->code,top_stop_bc) == 0){
			if(mm1.is_running_down()){
				d1 = 59.0;
				mm1.stop();
			}
			to_computer("top stop\n");
		} else{
			if(calibration_phase == POSTERS_PHASE_1){
				if(time_from_last > 2000 && time_from_last < 5000){
					poster_cnt++;
					to_computer("found new poster %d\n",poster_cnt);
				}
			}*/
		br->delete_code(rec);
	}else{
		printf("invalid code\n");
	}
}



void new_bc_wrap(){
	//piezo.write(0.5);
	pm.start_bc_timer();
	//evt.call_in(100,piezo_stop);
	evt.call(new_bc);
}

void mot_err_occ(bool occ){
	if(occ){
		printf("motor error occured\n");
	}else{
		printf("motor error released\n");
	}
}

void calibration_failed(){
	printf("calibration failed, retry\n");
	evt.call_in(2000,calibrate_wrap);
}

void init(){
	piezo.write(0.5);
	piezo.period_us(336);
	relay = 0;
	br = new EM1300(Y10,Y09,115200);
	br->attach_new_barcode_cb(evt.event(new_bc_wrap));
	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
	rm.attach_pushed(evt.event(button_pushed));
	rm.attach_released(evt.event(button_released));
	pm.attach_calibration_timeout_cb(evt.event(calibration_failed));
	if(rm.get_state(RMControllerONOFF)){
		pm.lock_mm();
		//pm.attach_calibration_done_cb(evt.event(start_poster_change));
		evt.call_in(2000,calibrate_wrap);
		poster_changing = true;
	}else{
		mm1.lock();
	}
	//mm1.lock();
	piezo.write(0);
	MotorsManager::attach_error_cb(evt.event(mot_err_occ));
	//piezo.write(0);
	//mm1.lock();

}




void loop(){
	br_timer.start();

	//evt.call_in(45000,poster_changer);
	to_computer("run vals %f %f\n",pm._time_to_run(2,1),pm._fx(1));
	evt.dispatch_forever();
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



