#include "byzance.h"
#include "MPU9150.h"

#include "Knock.h"

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

/*
 * Prototyp, který bude vybírat, kam se konzole vypisuje
 */
void to_computer(const char* format, ...);

void knock_detected(void);

bool knock_flag = false;

typedef enum : unsigned char {
	KNOCK_MEAS_WAITING,
	KNOCK_MEAS_RUNNING,
	KNOCK_MEAS_DONE,
} knock_meas_t;


Knock knock(X07, X06, X00);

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

	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

	to_computer("*************************************\n");
	to_computer("* KNOCK SENSOR CALIBRATION\n");
	to_computer("*************************************\n");

	Timer t;
	t.start();

	Timer length_acc;
	Timer length_mic;

	to_computer("Measuring resting values...\n");
	to_computer("Dont move board and stay quiet\n");
	ThisThread::sleep_for(5000);

	float sum_acc = 0;
	float sum_mic = 0;

	float offset_acc = 0;
	float offset_mic = 0;

	float max_acc = 0;
	float max_mic = 0;

	float coef_acc = 0;
	float coef_mic = 0;

	float threshold_acc = 0;
	float threshold_mic = 0;

	float tmp = 0;

	knock_meas_t meas_stage_acc = KNOCK_MEAS_WAITING;
	knock_meas_t meas_stage_mic = KNOCK_MEAS_WAITING;

	for(uint32_t i = 0; i<1000; i++){

		knock.read_raw_acc(&tmp);
		sum_acc+=tmp;

		knock.read_raw_mic(&tmp);
		sum_mic+=tmp;

		ThisThread::sleep_for(1);
	}

	offset_acc = sum_acc/1000.0;
	offset_mic = sum_mic/1000.0;

	to_computer("Offset acc = %f; mic = %f\n", offset_acc, offset_mic);
	to_computer("Now make strongest knock possible\n");

	for(uint32_t i = 0; i<3000; i++){

		knock.read_raw_acc(&tmp);
		if(tmp>max_acc){
			max_acc = tmp;
		}

		knock.read_raw_mic(&tmp);
		if(tmp>max_mic){
			max_mic = tmp;
		}

		ThisThread::sleep_for(1);
	}

	to_computer("Max acc = %f; mic = %f\n", max_acc, max_mic);

	coef_acc = 1.0/(max_acc - offset_acc);
	coef_mic = 1.0/(max_mic - offset_mic);

	to_computer("Coef acc = %f; mic = %f\n", coef_acc, coef_mic);

	threshold_acc = (max_acc - offset_acc)/2 + offset_acc;
	threshold_mic = (max_mic - offset_mic)/2 + offset_mic;

	to_computer("Threshold acc = %f; mic = %f\n", threshold_acc, threshold_mic);

	to_computer("Now repeat strongest knock possible\n");

	for(uint32_t i = 0; i<3000; i++){

			knock.read_raw_acc(&tmp);

			// accelerometer rise edge
			if(tmp>threshold_acc){
				if(meas_stage_acc == KNOCK_MEAS_WAITING){
					length_acc.start();
					to_computer("acc start\n");
					meas_stage_acc = KNOCK_MEAS_RUNNING;
				}

			// microphone fall edge
			} else {
				if(meas_stage_acc == KNOCK_MEAS_RUNNING){
					length_acc.stop();
					to_computer("acc stop\n");
					meas_stage_acc = KNOCK_MEAS_DONE;
				}
			}

			knock.read_raw_mic(&tmp);

			// microphone rise edge
			if(tmp>threshold_mic){
				if(meas_stage_mic == KNOCK_MEAS_WAITING){
					length_mic.start();
					to_computer("mic start\n");
					meas_stage_mic = KNOCK_MEAS_RUNNING;
				}
			} else {
				if(meas_stage_mic == KNOCK_MEAS_RUNNING){
					length_mic.stop();
					to_computer("mic stop\n");
					meas_stage_mic = KNOCK_MEAS_DONE;
				}
			}

			ThisThread::sleep_for(1);
		}

		to_computer("Lenght acc = %d; mic = %d\n", length_mic.read_ms(), length_mic.read_ms());

}

void loop(){

	while(1){

		if(knock_flag){
			to_computer("**************************\n");
			to_computer("**************************\n");
			to_computer("**************************\n");
			to_computer("*         KNOCKED\n");
			to_computer("**************************\n");
			to_computer("**************************\n");
			to_computer("**************************\n");
			knock_flag = false;
		} else {
			to_computer("waiting...\n");
		}

		ThisThread::sleep_for(100);
	}
}

void knock_detected(void){

	knock_flag = true;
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



