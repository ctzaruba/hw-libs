/*
 *
 * FIRMWARE URCENY DO TESTOVACIHO KITU PRO IODAG3E (ATE)
 *
 */

#include "byzance.h"
#include "Connector.h"
#include "TCA6424A.h"
#include "TK3G.h"

// LED has common cathode => inverted logic
#define LED_STATE_ON	0
#define LED_STATE_OFF	1

#define BUFFER_SIZE 500

// Function prototypes
void	incomming_msg_ioda(void);
void	incomming_msg_garfield(void);
void	usr_btn_rise();

typedef enum : unsigned char {
	TYPE_ATE,
	TYPE_DUT
} type_t;


Serial			garfield(Y00, Y01); // tx, rx
Serial			dut_ioda(X06, X07); // tx, rx
Serial			dbg(Y10, Y09); // tx, rx

Connector		connector_dut(&dut_ioda);
Connector		connector_garfield(&garfield);

InterruptIn 	usrBtn(USR);

DigitalOut 		ledRed(LED_RED);
DigitalOut 		ledGreen(LED_GREEN);
DigitalOut 		ledBlue(LED_BLUE);

TK3G 			tester;		// Tester object
volatile bool 	msg_flag_ioda_dut;
char 			msg_ioda_dut[BUFFER_SIZE];
volatile bool 	msg_flag_garfield;
char 			msg_garfield[BUFFER_SIZE];
char 			buffer[BUFFER_SIZE];
int 			rc = 0;
bool 			usr_btn_flag = 0;
Timer 			t;
bool 			measure_pwr = false;
type_t type;



void pre_init(){
	Byzance::led_module(false);

    ledRed		= LED_STATE_ON;
    ledGreen	= LED_STATE_ON;
    ledBlue		= LED_STATE_ON;
    ThisThread::sleep_for(250);
    ledRed		= LED_STATE_OFF;
	ledGreen	= LED_STATE_OFF;
	ledBlue		= LED_STATE_OFF;

	ByzanceLogger::init(&dbg);

	ByzanceLogger::set_level(DEBUG_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

	dbg.baud(115200);
}

void init(){
    dbg.printf("FIRMWARE TK3G ATE\n");

    usrBtn.rise(&usr_btn_rise);

    connector_dut.attach_incomming(&incomming_msg_ioda);
    connector_garfield.attach_incomming(&incomming_msg_garfield);

    connector_garfield.write("ATE:ready");

    t.start();

    rc = tester.init();
	if(rc){
		ledRed = 0;
		while(1){
			dbg.printf("expander1 connection failed!!!\n");
			ThisThread::sleep_for(1000);
			ledRed = !ledRed;
		}
	}
}

void loop(){
	if(t.read_ms() > 150){
	    ledRed		= !ledRed;
	    ledGreen	= !ledGreen;
	    ledBlue		= !ledBlue;
		t.reset();
		//dbg.printf("locked returned g %d  i %d\n",connector_garfield.get_locked(),connector_ioda.get_locked());
	}

	/*
	 * Messages from tested ioda to garfield
	 */
	if(msg_flag_ioda_dut){

		rc = connector_dut.lock();
		if(rc){
			dbg.printf("main: unable to lock idoa connector\n");
			goto GARFIELD_END;
		}
		rc = connector_garfield.lock();
		if(rc){
			dbg.printf("main: unable to lock garfield connector\n");
			goto GARFIELD_END;
		}
		//ThisThread::sleep_for(100);

		rc = connector_dut.read(msg_ioda_dut);
		if(rc>0){
			dbg.printf("msg from DUT (%d) = %s\n", rc, msg_ioda_dut);
			connector_garfield.write("DUT:%s", msg_ioda_dut);
		}

		msg_flag_ioda_dut = false;

		connector_dut.unlock();
		connector_garfield.unlock();
	}

	/*
	 * Messages from garfield to
	 * - testing IODA
	 * - tested IODA
	 */
	if(msg_flag_garfield){
		rc = connector_dut.lock();
		if(rc){
			dbg.printf("main: unable to lock DUT connector\n");
			goto GARFIELD_END;
		}
		rc = connector_garfield.lock();
		if(rc){
			dbg.printf("main: unable to lock garfield connector\n");
			goto GARFIELD_END;
		}
		//ThisThread::sleep_for(100);

		rc = connector_garfield.read(msg_garfield);

		if(rc<=0) {
			msg_flag_garfield = false;

			connector_garfield.unlock();
			connector_dut.unlock();
		}

		dbg.printf("msg from garfield (%d) = %s\n", rc, msg_garfield);

		if(strlen(msg_garfield) <= 4){
			dbg.printf("main: msg too short\n");
			goto GARFIELD_END;
		}

		// message for ioda
		if(strncmp(msg_garfield, "DUT", 3) == 0){
			type = TYPE_DUT;
		} else if (strncmp(msg_garfield, "ATE", 3) == 0){
			type = TYPE_ATE;
		} else {
			dbg.printf("main: prefix missing\n");
			goto GARFIELD_END;
		}

		//memset(buffer, 0x00 , BUFFER_SIZE);
		buffer[0] = 0x00;

		// remove prefix
		strcpy(buffer, msg_garfield + 4);

		dbg.printf("main: len = %d, msg = %s\n", strlen(buffer), buffer);

		// Commands for DUT?
		if(type == TYPE_DUT){
			// append newline char to message
			strcat(buffer, "\n");

			// Pass to DUT interface
			connector_dut.write(buffer);
		// Commands for ATE?
		} else if (type == TYPE_ATE){
			dbg.printf("main: ATE message = %s, len = %d\n", buffer, strlen(buffer));
			//ThisThread::sleep_for(100);

			// Commands for ATE
			if(strcmp(buffer, "ping") == 0){
				connector_garfield.write("ATE:ping=ok");
			} else if(strcmp(buffer, "restart") == 0){
				connector_garfield.write("ATE:restart=ok");
				NVIC_SystemReset();
			} else if(strncmp(buffer, "leds=", 4) == 0){
				tester.set_leds(buffer + 5);
				connector_garfield.write("ATE:leds=ok");

			// Testovaci IODA postupne prepne vsechny napajeci vetve
			// a zmeri si napeti na mericim pinu
			} else if(strcmp(buffer, "meas_pwr") == 0){
				char response[512];
				measure_pwr = true;

				// Tento kod pada, resp. pada odeslani pres connector
				/*response[0] = '\0';
				tester.measure_pwr(response);
				//dbg.printf("%s", response);
				//ThisThread::sleep_for(250);
				connector_garfield.write("ATE:meas_pwr=%s", "nefunguje");*/
			} else if(strcmp(buffer, "meas_pins") == 0){
			    char response[512];

			    tester.measure_pins(response);
			    connector_garfield.write("ATE:meas_pins=%s", response);
			} else if(strcmp(buffer, "read_dip") == 0){
			    char response[512];

			    tester.read_dip(response);
			    connector_garfield.write("ATE:read_dip=%s", response);
			} else if(strcmp(buffer, "ioda_restart") == 0){
				tester.ioda_restart();
				connector_garfield.write("ATE:ioda_restart=ok");
			} else if(strcmp(buffer, "ioda_bootloader") == 0){
				tester.ioda_bootloader();
				connector_garfield.write("ATE:ioda_bootloader=ok");
			} else if(strcmp(buffer, "bootloader") == 0){
				Byzance::set_restartbl();
				// todo: change
				NVIC_SystemReset();

			// Piezo beep functions
			} else if(strcmp(buffer, "beep_ok") == 0){
				tester.beep(50, PIEZO_PERIOD_OK);
				connector_garfield.write("ATE:beep_ok=ok");
			} else if(strcmp(buffer, "beep_error") == 0){
				tester.beep(50, PIEZO_PERIOD_ERROR);
				connector_garfield.write("ATE:beep_error=ok");

			// Debug functions for power rails control
			} else if(strcmp(buffer, "pwr_act") == 0){
				dbg.printf("poe_act\n");
				tester.cntrl_poe_act(true);
			} else if(strcmp(buffer, "pwr_pas_off") == 0){
				dbg.printf("poe_pas OFF\n");
				tester.cntrl_poe_pas(false);
			} else if(strcmp(buffer, "pwr_pas") == 0){
				dbg.printf("poe_pas\n");
				tester.cntrl_poe_pas(true);
			} else if(strcmp(buffer, "pwr_ext") == 0){
				dbg.printf("pwr_ext\n");
				tester.cntrl_ext_pwr(true);
			} else if(strcmp(buffer, "pwr_usb") == 0){
				dbg.printf("pwr_usb\n");
				tester.cntrl_usb_pwr(true);
			} else if(strcmp(buffer, "pwr_off") == 0){
				dbg.printf("pwr_off\n");
				tester.cntrl_poe_act(false);
				tester.cntrl_poe_pas(false);
				tester.cntrl_usb_pwr(false);
				tester.cntrl_ext_pwr(false);
			}
		}
GARFIELD_END:

		msg_flag_garfield = false;

		connector_garfield.unlock();
		connector_dut.unlock();
	}

	// User button pressed - send information to Garfield (start DUT hardware testing)
	if(usr_btn_flag){
		connector_garfield.write("ATE:btn=1");
		usr_btn_flag = 0;
	}

	// Process power measurement
	if(measure_pwr){
		char tmp_pwr[512];
		measure_pwr = false;

		tmp_pwr[0] = '\0';
		tester.measure_pwr(tmp_pwr);

		//dbg.printf("%s", tmp_pwr);
		connector_garfield.write("ATE:meas_pwr=%s", tmp_pwr);
	}
	ThisThread::sleep_for(5);
}


void incomming_msg_ioda(void){
	// its not possible to use serial here because it's an interrupt
	msg_flag_ioda_dut = true;
}


void incomming_msg_garfield(void){
	// its not possible to use serial here because it's an interrupt
	msg_flag_garfield = true;
}

void usr_btn_rise(){
	// its not possible to use serial here because it's an interrupt
	usr_btn_flag = true;
}

