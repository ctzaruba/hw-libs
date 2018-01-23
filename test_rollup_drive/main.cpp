#include "byzance.h"
#include "RollerDrive.h"


//PCA9536 expander(X07,X06);

RollerDrive * roller;

DigitalIn btn_usr(USER_BUTTON);







//initiate AM2302 sensor
//DHT sensor(X10, AM2302);

int err;
#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

char c = 0;
DigitalOut ledGrn(LED_GREEN);
DigitalOut ledBlue(LED_BLUE);

/*
 * serial RX interrupt callback
 */
void received_char() {
	c = pc.getc();
}

void pre_init(){

#if BYZANCE_OVER_USB
	ByzanceLogger::init(&usb);
#else
	ByzanceLogger::init(&pc);
	pc.baud(115200);

	pc.attach(&received_char, Serial::RxIrq);
#endif
	ByzanceLogger::set_level(DEBUG_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);
}


void init(){
#if BYZANCE_OVER_USB
	usb.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	usb.printf("Waiting for init...\n");
	usb.printf("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
#else
    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Waiting for init...\n");
	pc.printf("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
#endif
	//printf("setting output returned %d\n",expander.set_all_outputs());;



	Byzance::led_module(false);

	Thread::wait(1000);
	roller = new RollerDrive();
}



void loop(){
	static uint8_t i = 0;


	if(i == 8){
		ledBlue = 0;
		i = 0;
	}
	i++;
	ledGrn = 0;
	Thread::wait(100);

	ledGrn = 1;
	ledBlue = 1;
	Thread::wait(500);




	//roller.test_io();
	//printf("State: now=%d, last=%d\n", roller->test_get_state_now(), roller->test_get_state_last());
	//roller->test_io();

	if(c != 0){
		pc.printf("\n==================================\n");
		switch(c){
			/*case 'a':
				pc.printf("cmd: RUN_UP\n");
				roller->test_set_event(SYSTEM_EVENT_RUN_UP);
				break;
			case 's':
				pc.printf("cmd: STOP\n");
				roller->test_set_event(SYSTEM_EVENT_STOP);
				break;
			case 'd':
				pc.printf("cmd: RUN_DOWN\n");
				roller->test_set_event(SYSTEM_EVENT_RUN_DOWN);
				break;*/

			case '1':
				pc.printf("cmd: set_poster=1\n");
				roller->set_poster(1);
				break;

			case '2':
				pc.printf("cmd: set_poster=2\n");
				roller->set_poster(2);
				break;

			case '3':
				pc.printf("cmd: set_poster=3\n");
				roller->set_poster(3);
				break;

			case '4':
				pc.printf("cmd: set_poster=4\n");
				roller->set_poster(4);
				break;

			case '5':
				pc.printf("cmd: set_poster=5\n");
				roller->set_poster(5);
				break;

			case '6':
				pc.printf("cmd: set_poster=6\n");
				roller->set_poster(6);
				break;

			case 'q':
				pc.printf("cmd: rele = 0\n");
				roller->test_rele(0);
				break;
			case 'w':
				pc.printf("cmd: rele = 1\n");
				roller->test_rele(1);
				break;
			case 'y':
				pc.printf("cmd: MODE_POSTER\n");
				roller->set_mode(MODE_POSTER);
				break;
			case 'x':
				pc.printf("cmd: MODE_AUTO\n");
				roller->set_mode(MODE_AUTO);
				break;
			case 'c':
				pc.printf("cmd: MODE_CALIB\n");
				//roller->set_mode(MODE_CALIB);
				roller->calibration();

				break;
			case 'v':
				pc.printf("cmd: MODE_MAN\n");
				roller->set_mode(MODE_MAN);
				break;

			case 'k':
				pc.printf("cmd: set_auto_mode_period(6000)\n");
				roller->set_auto_mode_period(6000);
				break;

			case 'l':
				pc.printf("cmd: set_auto_mode_period(12000)\n");
				roller->set_auto_mode_period(12000);
				break;


			case 'r':
				pc.printf("cmd: set_auto_mode_range(1, get_poster_count())\n");
				roller->set_auto_mode_range(1, roller->get_poster_count());
				break;


			case 't':
				pc.printf("cmd: set_auto_mode_range(1, 2)\n");
				roller->set_auto_mode_range(1, 2);
				break;

			case 'z':
				pc.printf("cmd: set_auto_mode_range(2, 3)\n");
				roller->set_auto_mode_range(2, 3);
				break;

			case 'u':
				pc.printf("cmd: set_auto_mode_range(4, 4)\n");
				roller->set_auto_mode_range(4, 4);
				break;



			// individual
			case 'a':
				pc.printf("cmd: run_ind_motors_stop()\n");
				roller->run_ind_motors_stop();
				break;

			case 's':
				pc.printf("cmd: run_ind_motors_up(true,  true)\n");
				roller->run_ind_motors_up(true,  true);
				break;
			case 'd':
				pc.printf("cmd: run_ind_motors_up(false,  true)\n");
				roller->run_ind_motors_up(false,  true);
				break;
			case 'f':
				pc.printf("cmd: run_ind_motors_up(true, false)\n");
				roller->run_ind_motors_up(true,  false);
				break;

			case 'g':
				pc.printf("cmd: run_ind_motors_down(true,  true)\n");
				roller->run_ind_motors_down(true,  true);
				break;
			case 'h':
				pc.printf("cmd: run_ind_motors_down(false,  true)\n");
				roller->run_ind_motors_down(false,  true);
				break;
			case 'j':
				pc.printf("cmd: run_ind_motors_down(true, false)\n");
				roller->run_ind_motors_down(true,  false);
				break;


			/*case 'f':
				pc.printf("cmd: set_poster=4\n");
				roller.set_poster(4);
				break;

			case 'q':
				pc.printf("cmd: stop\n");
				roller.stop();
				break;
			case 'w':
				pc.printf("cmd: enable_automatic_mode\n");
				roller.enable_automatic_mode();
				break;*/

			case 'p':
						pc.printf("cmd: restart....\n");
						Thread::wait(150);
						__NVIC_SystemReset();
						break;



			default:
				pc.printf("cmd=default - %c (0x%02X)\n", c, c);
		}
	}
	c = 0;
}



