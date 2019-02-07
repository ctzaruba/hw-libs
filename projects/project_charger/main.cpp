#include "byzance.h"
#include "EvseController.h"
#include "MFRC522.h"
#include "SocketLocker.h"

EvseController _evse;
#define BYZANCE_OVER_USB 0

constexpr bool maincpp_DEBUGGING = true;
constexpr DebugLevel_t maincpp_DEBUGGING_LEVEL = DEBUG_LEVEL_TRACE;
REGISTER_DEBUG(maincpp);

#include "OledDisplaySSD1322.h"
#include "UIController.h"

enum{
	STATE_WAITING_CHECK_IN,
	STATE_WAITING_CARD_CHECK,
	STATE_WAITIGN_START_BUTTON,
	STATE_LOCKING,
	STATE_INITIATING_CHARGE,
	STATE_INIT_FAILED,
	STATE_CHARGING,
	STATE_WAITING_CHECK_OUT,
	STATE_DEINITIATING_CHARGE,
	STATE_UNLOCKING
};

MFRC522	_rfid(X07, X06, X15);
UIController *ui;
SocketLocker _lock(M_MOTOR_IN1,M_MOTOR_IN2,M_LOCK);
EventQueue _queue;
uint8_t _state = STATE_WAITING_CHECK_IN;

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

uint32_t tmp32 = 0;
time_t timestamp;
/*
 * Prototyp, který bude vybírat, kam se konzole vypisuje
 */
void to_computer(const char* format, ...);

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

void _enter_state(uint8_t state){
	int rc = 0;
	switch(state){
	case STATE_WAITING_CHECK_IN:
		ui->set_state(UIController_WAITING_FOR_CARD);
		_state = state;
		break;

	case STATE_WAITING_CARD_CHECK:
		ui->set_state(UIController_WAITING_FOR_CHECK);
		_queue.call_in(2000,_enter_state,STATE_WAITIGN_START_BUTTON);
		_state = state;
		break;

	case STATE_WAITIGN_START_BUTTON:
		ui->set_state(UIController_WAITING_FOR_CABLE);
		_state = state;
		break;

	case STATE_LOCKING:
		_lock.lock();
		ui->set_state(UIController_WAITING_FOR_LOCK);
		_state = state;
		break;

	case STATE_INITIATING_CHARGE:
		rc = _evse.start_charging(0.5);
		if(rc != 0){
			__ERROR("already charging\n");
			_queue.call(_enter_state,STATE_CHARGING);
		}
		ui->set_state(UIController_CHARGING_INIT);
		__TRACE("state initiating charge\n");
		_state = state;
		break;

	case STATE_INIT_FAILED:
		__TRACE("setting state STATE_INIT_FAILED\n");
		_state = state;
		ui->set_state(UIController_INIT_FAIL);
		break;

	case STATE_CHARGING:
		ui->set_state(UIController_LOCKED_AND_CHARGING);
		_state = state;
		break;

	case STATE_WAITING_CHECK_OUT:
		ui->set_state(UIController_WAITING_FOR_CARD_UNLOCK);
		_state = state;
		break;

	case STATE_DEINITIATING_CHARGE:
		if(_evse.get_evse_state() == EVSE_NOT_CHARGING){	//already not charging
			_queue.call(_enter_state,STATE_UNLOCKING);
		}else{
			ui->set_state(UIController_CHARGING_DEINIT);
			rc = _evse.stop_charging();	//stop and wait for callback
			if(rc){
				__ERROR("unexpected error during charging deinit\n");
			}
		}
		_state = state;
		break;

	case STATE_UNLOCKING:
		ui->set_state(UIController_WAITING_FOR_UNLOCK);
		_state = state;
		_lock.unlock();	//unlock and wait for callback
	}
}

void _locker_cb(int8_t state){
	switch(state){
	case LOCKER_STATE_UNLOCK_FAIL:
		__TRACE("LOCKER_STATE_UNLOCK_FAIL\n");
		break;
	case LOCKER_STATE_LOCK_FAIL:
		__TRACE("LOCKER_STATE_LOCK_FAIL\n");
		break;
	case LOCKER_STATE_LOCKED:
		__TRACE("LOCKER_STATE_LOCKED\n");
		break;
	case LOCKER_STATE_UNLOCKED:
		__TRACE("LOCKER_STATE_UNLOCKED\n");
		break;
	case LOCKER_STATE_LOCKING:
		__TRACE("LOCKER_STATE_LOCKING\n");
		break;
	case LOCKER_STATE_UNLOCKING:
		__TRACE("LOCKER_STATE_UNLOCKING\n");
		break;
	}
	if(_state == STATE_LOCKING){
		if(state == LOCKER_STATE_LOCKED || state == LOCKER_STATE_LOCK_FAIL){
			_enter_state(STATE_INITIATING_CHARGE);
		}
	}
	if(_state == STATE_UNLOCKING){
		if(state == LOCKER_STATE_UNLOCKED || state == LOCKER_STATE_UNLOCK_FAIL){
			_enter_state(STATE_WAITING_CHECK_IN);
		}
	}
}

void _evse_state_changed(int8_t state){
	switch(state){
	case EVSE_INITIATING_CHARGE:
		__TRACE("EVSE_INITIATING_CHARGE\n");
		break;
	case EVSE_CHARGING:
		if(_state == STATE_INITIATING_CHARGE){
			_enter_state(STATE_CHARGING);
		}
		__TRACE("EVSE_CHARGING\n");
		break;
	case EVSE_DEINITIATING_CHARGE:
		__TRACE("EVSE_DEINITIATING_CHARGE\n");
		break;
	case EVSE_NOT_CHARGING:
		__TRACE("EVSE_NOT_CHARGING\n");
		if(_state == STATE_DEINITIATING_CHARGE){
			_enter_state(STATE_UNLOCKING);//_lock.unlock();
		}else if(_state == STATE_CHARGING){
			ui->set_state(UIController_CHARGING_CANCELED);
		}else if(_state == STATE_INITIATING_CHARGE){
			_queue.call(_enter_state,STATE_INIT_FAILED);//ui->set_state(UIController_INIT_FAIL);
		}
		break;
	}
}


void _start_pressed(){
	if(_state == STATE_WAITIGN_START_BUTTON){
		int8_t pp = _evse.get_pp_state();
		int8_t cp = _evse.get_cp_state();
		if(pp == PP_STATE_DISCONNECT || pp == PP_STATE_ERROR){
			ui->set_state(UIController_CABLE_NOT_CONNECTED);
			return;
		}

		if(cp != CP_STATE_B){
			ui->set_state(UIController_VEHICLE_NOT_CONNECTED);
			return;
		}
		_enter_state(STATE_LOCKING);
	}
}

void _stop_pressed(){
	if(_state == STATE_CHARGING || _state == STATE_INIT_FAILED){
		_queue.call(_enter_state,STATE_WAITING_CHECK_OUT);
	}

	if(_state == STATE_WAITIGN_START_BUTTON){
		_queue.call(_enter_state,STATE_WAITING_CHECK_IN);
	}
}


void check_rfid(){
	if (_rfid.PICC_IsNewCardPresent()){
		if (_rfid.PICC_ReadCardSerial()){
			// Print Card UID
			/*
			to_computer("Card UID: ");
			for (uint8_t i = 0; i < _rfid.uid.size; i++){
				to_computer("%02X", _rfid.uid.uidByte[i]);
			}
			to_computer("\n");
			*/
			if(_state == STATE_WAITING_CHECK_IN){
				_enter_state(STATE_WAITING_CARD_CHECK);
			}else if(_state == STATE_WAITING_CHECK_OUT){
				_enter_state(STATE_DEINITIATING_CHARGE);
			}
		}
	}
}

void init(){
	//_pwm.period(0.001);
	//_pwm.write(0.5);
    timestamp = 0;
    //set_time(timestamp);

    ui = new UIController();
    ui->attach_start_pushed(_queue.event(_start_pressed));
    ui->attach_stop_pushed(_queue.event(_stop_pressed));
    _enter_state(STATE_WAITING_CHECK_IN);//ui->set_state(UIController_WAITING_FOR_CARD);
	int rc = _rfid.PCD_Init();
	if(rc){
		__ERROR("RFID init failed rc = %d\n",rc);
	} else {
		__INFO("RFID init done\n");
	}
	_lock.attach_state_changed_cb(_queue.event(_locker_cb));
	_evse.attach_evse_state_cb(_evse_state_changed);
	_evse.chain(&_queue);
	_queue.call_every(200,check_rfid);
}






void loop(){
	_queue.dispatch_forever();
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



