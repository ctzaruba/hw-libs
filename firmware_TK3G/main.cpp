/*
 *
 * FIRMWARE UR�EN� DO TESTOVAC�HO KITU PRO YODAG3E
 *
 */

#include "byzance.h"
#include "Connector.h"
#include "TCA6424A.h"
#include "TK3G.h"

// LED has common cathode => inverted logic
#define LED_STATE_ON	0
#define LED_STATE_OFF	1

Serial		garfield(Y10, Y09); // tx, rx
Serial		yoda(X06, X07); // tx, rx
Serial		dbg(Y00, Y01); // tx, rx

Connector	connector_yoda(&yoda);
Connector	connector_garfield(&garfield);

InterruptIn usrBtn(USR);

DigitalOut ledRed(LED_RED);
DigitalOut ledGreen(LED_GREEN);
DigitalOut ledBlue(LED_BLUE);

/*
 * Tester object
 */
TK3G tester;


#define BUFFER_SIZE 128

volatile bool msg_flag_yoda;
char msg_yoda[BUFFER_SIZE];

volatile bool msg_flag_garfield;
char msg_garfield[BUFFER_SIZE];

char buffer[BUFFER_SIZE];

int rc = 0;

bool usr_btn_flag = 0;

Timer t;

/*
 * function prototypes
 */
void	incomming_msg_yoda(void);
void	incomming_msg_garfield(void);
void	usr_btn_rise();

typedef enum : unsigned char {
	TYPE_TK3G,
	TYPE_YODA
} type_t;

type_t type;

void pre_init(){

	Byzance::led_module(false);

    ledRed		= LED_STATE_ON;
    ledGreen	= LED_STATE_ON;
    ledBlue		= LED_STATE_ON;
    Thread::wait(100);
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

    usrBtn.rise(&usr_btn_rise);

    connector_yoda.attach_incomming(&incomming_msg_yoda);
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

	if(t.read_ms()>1000){

	    ledRed		= !ledRed;
	    ledGreen	= !ledGreen;
	    ledBlue		= !ledBlue;

		t.reset();
	}

	/*
	 * Messages from tested yoda to garfield
	 */
	if(msg_flag_yoda){

		connector_yoda.lock();
		connector_garfield.lock();

		rc = connector_yoda.read(msg_yoda);
		if(rc>0){
			dbg.printf("msg from yoda (%d) = %s\n", rc, msg_yoda);

			connector_garfield.write("YODA:%s", msg_yoda);


		}

		msg_flag_yoda = false;

		connector_yoda.unlock();
		connector_garfield.unlock();
	}

	/*
	 * Messages from garfield to
	 * - testing yoda TK3G
	 * - tested yoda YODA
	 */
	if(msg_flag_garfield){

		//ledRed = !ledRed;

		connector_garfield.lock();
		connector_yoda.lock();

		rc = connector_garfield.read(msg_garfield);

		if(rc<=0) {
			msg_flag_garfield = false;

			connector_garfield.unlock();
			connector_yoda.unlock();
		}

		dbg.printf("msg from garfield (%d) = %s\n", rc, msg_garfield);

		if(strlen(msg_garfield)<=5){
			dbg.printf("main: msg too short\n");
			goto GARFIELD_END;
		}

		// message for yoda
		if(strncmp(msg_garfield, "YODA", 4)==0){

			type = TYPE_YODA;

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

		if(type==TYPE_YODA){

			// append newline char to message
			strcat(buffer, "\n");

			// pass to yoda interface
			connector_yoda.write(buffer);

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

				tester.measure_pwr(response);

				connector_garfield.write("TK3G:meas_pwr=%s", response);

			} else if(strcmp(buffer, "meas_pins")==0){

			    char response[512];

			    tester.measure_pins(response);

			    connector_garfield.write("TK3G:meas_pins=%s", response);

			} else if(strcmp(buffer, "read_dip")==0){

			    char response[512];

			    tester.read_dip(response);

			    connector_garfield.write("TK3G:read_dip=%s", response);

			} else if(strcmp(buffer, "yoda_restart")==0){

				tester.yoda_restart();

				connector_garfield.write("TK3G:yoda_restart=ok");

			} else if(strcmp(buffer, "yoda_bootloader")==0){

				tester.yoda_bootloader();
				connector_garfield.write("TK3G:yoda_bootloader=ok");

			} else if(strcmp(buffer, "bootloader")==0){

				Byzance::set_restartbl();

				// todo: change
				NVIC_SystemReset();

			}

		}

		GARFIELD_END:

		msg_flag_garfield = false;

		connector_garfield.unlock();
		connector_yoda.unlock();
	}

	if(usr_btn_flag){

		connector_garfield.write("TK3G:btn=1");

		usr_btn_flag = 0;
	}

	Thread::wait(1);

}

void incomming_msg_yoda(void){

	//dbg.printf("rcvd msg yoda\n");

	msg_flag_yoda = true;

}

void incomming_msg_garfield(void){
	// its not possible to use serial here because it's an interrupt
	msg_flag_garfield = true;
}

void usr_btn_rise(){
	// its not possible to use serial here because it's an interrupt
	usr_btn_flag = true;
}

