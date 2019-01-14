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

Knock knock(X07, X06, X00);

typedef enum : unsigned char {
	KNOCK_STAGE_IDLE, 		// nothing is happening
	KNOCK_STAGE_KNOCKING1,	// knocking1 in progress
	KNOCK_STAGE_KNOCKED,	// somebody knocked 3 times and waiting for confirmation
	KNOCK_STAGE_KNOCKING2,	// knocking2 in progress
	KNOCK_STAGE_CONFIRMED,	// knocking confirmed -> call izs
} izs_stage_t;

#define KNOCK_INTERVAL_BETWEEN		3000
#define KNOCK_INTERVAL_KNOCKED		20000
#define KNOCK_INTERVAL_CONFIRMED	60000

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

	knock.attach_knock_detection(&knock_detected);

	knock.start();

}

void loop(){

	izs_stage_t stage = KNOCK_STAGE_IDLE;
	int knocks = 0;
	Timer t;
	t.start();

	int pomocny;

	while(1){

		if(pomocny==100){
			to_computer("t = %d\n", t.read_ms());
			pomocny = 0;
		}

		pomocny++;

		// switch from KNOCKING1 back to Idle (because of timeout)
		if((stage == KNOCK_STAGE_KNOCKING1) && (t.read_ms()>KNOCK_INTERVAL_BETWEEN)){
			to_computer("stage KNOCKING1 -> IDLE\n");
			knocks = 0;
			stage = KNOCK_STAGE_IDLE;
		}

		// switch from KNOCKED back to Idle (because of timeout)
		if((stage == KNOCK_STAGE_KNOCKED) && (t.read_ms()>KNOCK_INTERVAL_KNOCKED)){
			to_computer("stage KNOCKED -> IDLE\n");
			knocks = 0;
			stage = KNOCK_STAGE_IDLE;
		}

		// switch from KNOCKING2 back to Idle (because of timeout)
		if((stage == KNOCK_STAGE_KNOCKING2) && (t.read_ms()>KNOCK_INTERVAL_BETWEEN)){
			to_computer("stage KNOCKING2 -> IDLE\n");
			knocks = 0;
			stage = KNOCK_STAGE_IDLE;
		}

		// switch from CONFIRMED back to Idle (because of timeout)
		if((stage == KNOCK_STAGE_CONFIRMED) && (t.read_ms()>KNOCK_INTERVAL_CONFIRMED)){
			to_computer("stage CONFIRMED -> IDLE\n");
			knocks = 0;
			stage = KNOCK_STAGE_IDLE;
		}

		if(knock_flag){

			if(stage == KNOCK_STAGE_CONFIRMED){

				// no knock increment

				to_computer("**************************\n");
				to_computer("**************************\n");
				to_computer("**************************\n");
				to_computer("*   EMERGENCY MODE        \n");
				to_computer("*   Waiting to cool down  \n");
				to_computer("**************************\n");
				to_computer("**************************\n");
				to_computer("**************************\n");

			} else {

				knocks++;

				to_computer("**************************\n");
				to_computer("**************************\n");
				to_computer("**************************\n");
				to_computer("*       KNOCK counter = %d\n", knocks);
				to_computer("**************************\n");
				to_computer("**************************\n");
				to_computer("**************************\n");

				t.reset();
			}

			if(stage==KNOCK_STAGE_IDLE){
				stage = KNOCK_STAGE_KNOCKING1;
				to_computer("stage IDLE -> KNOCKING1\n");

			}

			if(stage==KNOCK_STAGE_KNOCKED){
				stage = KNOCK_STAGE_KNOCKING2;
				to_computer("stage KNOCKED -> KNOCKING2\n");
			}

			if(knocks==3){

				if(stage==KNOCK_STAGE_KNOCKING1){
					stage = KNOCK_STAGE_KNOCKED;
					to_computer("stage KNOCKING1 -> KNOCKED\n");
				} else if(stage == KNOCK_STAGE_KNOCKING2){
					stage = KNOCK_STAGE_CONFIRMED;
					to_computer("stage KNOCKING2 -> CONFIRMED\n");
				}

				knocks = 0;

			}

			knock_flag = false;
		} else {
			//to_computer("waiting...\n");
		}

		ThisThread::sleep_for(10);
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



