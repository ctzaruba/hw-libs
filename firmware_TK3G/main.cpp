/*
 *
 * FIRMWARE UR�EN� DO TESTOVAC�HO KITU PRO IODAG3E
 *
 */

#include "byzance.h"
#include "Connector.h"
#include "TCA6424A.h"
#include "TK3G.h"

// LED has common cathode => inverted logic
#define LED_STATE_ON	0
#define LED_STATE_OFF	1

Serial		garfield(Y00, Y01); // tx, rx
Serial		ioda(X06, X07); // tx, rx
Serial		dbg(Y10, Y09); // tx, rx

Connector	connector_ioda(&ioda);
Connector	connector_garfield(&garfield);

//InterruptIn usrBtn(USR);

DigitalOut ledRed(LED_RED);
DigitalOut ledGreen(LED_GREEN);
DigitalOut ledBlue(LED_BLUE);

/*
 * Tester object
 */
TK3G tester;


#define BUFFER_SIZE 500	//180

volatile bool msg_flag_ioda;
char msg_ioda[BUFFER_SIZE];
volatile bool msg_flag_garfield;
char msg_garfield[BUFFER_SIZE];
char buffer[BUFFER_SIZE];
int rc = 0;
bool usr_btn_flag = 0;
Timer t;
bool measure_pwr = false;

/*
 * function prototypes
 */
void	incomming_msg_ioda(void);
void	incomming_msg_garfield(void);
void	usr_btn_rise();

typedef enum : unsigned char {
	TYPE_TK3G,
	TYPE_IODA
} type_t;

type_t type;

void pre_init(){

	Byzance::led_module(false);

    ledRed		= LED_STATE_ON;
    ledGreen	= LED_STATE_ON;
    ledBlue		= LED_STATE_ON;
    Thread::wait(250);
    ledRed		= LED_STATE_OFF;
	ledGreen	= LED_STATE_OFF;
	ledBlue		= LED_STATE_OFF;

	ByzanceLogger::init(&dbg);

	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

	dbg.baud(115200);
}

void init(){
    dbg.printf("FIRMWARE TK3G 1\n");

   // usrBtn.rise(&usr_btn_rise);

    connector_ioda.attach_incomming(&incomming_msg_ioda);
    connector_garfield.attach_incomming(&incomming_msg_garfield);

    connector_garfield.write("TK3G:ready");

    t.start();

    rc = tester.init();
	if(rc){
		ledRed = 0;
		while(1){
			dbg.printf("expander1 connection failed!!!\n");
			Thread::wait(1000);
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


		/*dbg.printf("_meas_ext_pwr_curr()=%f\n", tester._meas_ext_pwr_curr());
		dbg.printf("_meas_poe_pas_curr()=%f\n", tester._meas_poe_pas_curr());
		dbg.printf("_meas_usb_pwr_curr()=%f\n", tester._meas_usb_pwr_curr());
		dbg.printf("_meas_ext_pwr_curr()=%f\n", tester._meas_ext_pwr_curr());
		dbg.printf("\n");*/



		/*dbg.printf("_meas_vbus_volt()=%f\n", tester._meas_vbus_volt());
		dbg.printf("_meas_3v3_volt()=%f\n", tester._meas_3v3_volt());

		tester.measure_poe_act(buffer);
		dbg.printf("measure_poe_act=%s\n", buffer);

		tester.measure_poe_pas(buffer);
		dbg.printf("measure_poe_pas=%s\n", buffer);

		tester.measure_usb_pwr(buffer);
		dbg.printf("measure_usb_pwr=%s\n", buffer);

		tester.measure_ext_pwr(buffer);
		dbg.printf("measure_ext_pwr=%s\n", buffer);*/

		/*tester.measure_pwr(buffer);
		dbg.printf("%s", buffer);

		dbg.printf("\n");/**/
	}

	/*
	 * Messages from tested ioda to garfield
	 */
	if(msg_flag_ioda){

		connector_ioda.lock();
		connector_garfield.lock();
		Thread::wait(100);

		rc = connector_ioda.read(msg_ioda);
		if(rc>0){
			dbg.printf("msg from ioda (%d) = %s\n", rc, msg_ioda);
			connector_garfield.write("IODA:%s", msg_ioda);
		}

		msg_flag_ioda = false;

		connector_ioda.unlock();
		connector_garfield.unlock();
	}

	/*
	 * Messages from garfield to
	 * - testing IODA
	 * - tested IODA
	 */
	if(msg_flag_garfield){
		connector_garfield.lock();
		connector_ioda.lock();
		Thread::wait(100);

		rc = connector_garfield.read(msg_garfield);

		if(rc<=0) {
			msg_flag_garfield = false;

			connector_garfield.unlock();
			connector_ioda.unlock();
		}

		dbg.printf("msg from garfield (%d) = %s\n", rc, msg_garfield);

		if(strlen(msg_garfield)<=5){
			dbg.printf("main: msg too short\n");
			goto GARFIELD_END;
		}

		// message for ioda
		if(strncmp(msg_garfield, "IODA", 4)==0){
			type = TYPE_IODA;
		} else if (strncmp(msg_garfield, "TK3G", 4)==0){
			type = TYPE_TK3G;
		} else {
			dbg.printf("main: prefix missing\n");
			goto GARFIELD_END;
		}

		//memset(buffer, 0x00 , BUFFER_SIZE);
		buffer[0] = 0x00;

		// remove prefix
		strcpy(buffer, msg_garfield+5);

		dbg.printf("main: len = %d, msg = %s\n", strlen(buffer), buffer);

		if(type==TYPE_IODA){
			// append newline char to message
			strcat(buffer, "\n");

			// pass to ioda interface
			connector_ioda.write(buffer);
		} else if (type==TYPE_TK3G){
			dbg.printf("main: TK3G message = %s, len = %d\n", buffer, strlen(buffer));
			Thread::wait(100);

			// message for TK3G
			if(strcmp(buffer, "ping")==0){
				connector_garfield.write("TK3G:ping=ok");
			} else if(strcmp(buffer, "restart")==0){
				connector_garfield.write("TK3G:restart=ok");
				// TODO: do restart
			} else if(strncmp(buffer, "leds=", 5)==0){
				tester.set_leds(buffer+5);
				connector_garfield.write("TK3G:leds=ok");

			/*
			 * Testovac� IODA postupn� p�epne v�echny nap�jec� v�tve
			 * a zm��� si nap�t� na m��ic�m pinu
			 */
			} else if(strcmp(buffer, "meas_pwr")==0){
				char response[512];
				measure_pwr = true;

				// Tento kod pada, resp. pada odeslani pres connector
				/*response[0] = '\0';
				tester.measure_pwr(response);
				//dbg.printf("%s", response);
				//Thread::wait(250);
				connector_garfield.write("TK3G:meas_pwr=%s", "naser si");*/
			} else if(strcmp(buffer, "meas_pins")==0){
			    char response[512];

			    tester.measure_pins(response);
			    connector_garfield.write("TK3G:meas_pins=%s", response);
			} else if(strcmp(buffer, "read_dip")==0){
			    char response[512];

			    tester.read_dip(response);
			    connector_garfield.write("TK3G:read_dip=%s", response);
			} else if(strcmp(buffer, "ioda_restart")==0){
				tester.ioda_restart();
				connector_garfield.write("TK3G:ioda_restart=ok");
			} else if(strcmp(buffer, "ioda_bootloader")==0){
				tester.ioda_bootloader();
				connector_garfield.write("TK3G:ioda_bootloader=ok");
			} else if(strcmp(buffer, "bootloader")==0){
				Byzance::set_restartbl();

				// todo: change
				NVIC_SystemReset();
			}
		}

		GARFIELD_END:

		msg_flag_garfield = false;

		connector_garfield.unlock();
		connector_ioda.unlock();
	}

	if(usr_btn_flag){
		connector_garfield.write("TK3G:btn=1");
		usr_btn_flag = 0;
	}

	// Process power measurement
	if(measure_pwr){
		char tmp_pwr[512];
		measure_pwr = false;

		tmp_pwr[0] = '\0';
		tester.measure_pwr(tmp_pwr);

		dbg.printf("%s", tmp_pwr);
		connector_garfield.write("TK3G:meas_pwr=%s", tmp_pwr);
	}

	Thread::wait(5);
}


void incomming_msg_ioda(void){
	// its not possible to use serial here because it's an interrupt
	msg_flag_ioda = true;
}


void incomming_msg_garfield(void){
	// its not possible to use serial here because it's an interrupt
	msg_flag_garfield = true;
}

void usr_btn_rise(){
	// its not possible to use serial here because it's an interrupt
	usr_btn_flag = true;
}

