/*
 *
 * FIRMWARE URČENÝ DO TESTOVACÍHO KITU PRO YODAG3E
 *
 */

#include "byzance.h"
#include "Connector.h"
#include "TCA6424A.h"
#include "TK3G.h"

// LED has common cathode => inverted logic
#define LED_STATE_ON	0
#define LED_STATE_OFF	1

Serial		garfield(PC_6, PC_7); // tx, rx
Serial		yoda(PB_6, PB_7); // tx, rx
Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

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

bool msg_flag_yoda;
char msg_yoda[BUFFER_SIZE];

bool msg_flag_garfield;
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

	ByzanceLogger::init(&pc);

	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

	pc.baud(115200);

}

void init(){

    pc.printf("FIRMWARE TK3G\n");

    usrBtn.rise(&usr_btn_rise);

    connector_yoda.attach_incomming(&incomming_msg_yoda);
    connector_garfield.attach_incomming(&incomming_msg_garfield);

    //connector_yoda.prefix("YODA");
    //connector_garfield.prefix("TK3G");

    connector_garfield.write("ready");

    t.start();

    rc = tester.init();
	if(rc){
		ledRed = 0;
		while(1){
			pc.printf("expander1 connection failed!!!\n");
			Thread::wait(1000);
			ledRed != ledRed;
		}
	}

}

void loop(){

	/*
	 * Messages from tested yoda to garfield
	 */
	if(msg_flag_yoda){

		rc = connector_yoda.read(msg_yoda);
		pc.printf("msg from yoda (%d) = %s\n", rc, msg_yoda);

		connector_garfield.write("YODA:%s", msg_yoda);

		msg_flag_yoda = false;
	}

	/*
	 * Messages from garfield to
	 * - testing yoda TK3G
	 * - tested yoda YODA
	 */
	if(msg_flag_garfield){

		//ledRed = !ledRed;

		rc = connector_garfield.read(msg_garfield);
		pc.printf("msg from garfield (%d) = %s\n", rc, msg_garfield);

		// message for yoda
		if(strncmp(msg_garfield, "YODA", 4)==0){

			type = TYPE_YODA;

		} else if (strncmp(msg_garfield, "TK3G", 4)==0){

			type = TYPE_TK3G;

		}

		memset(buffer, 0x00 , BUFFER_SIZE);

		// remove prefix
		strcpy(buffer, msg_garfield+5);


		pc.printf("main: len = %d, msg = %s\n", strlen(buffer), buffer);

		if(type==TYPE_YODA){

			// append newline char to message
			strcat(buffer, "\n");

			// pass to yoda interface
			connector_yoda.write(buffer);

		} else if (type==TYPE_TK3G){

			pc.printf("main: TK3G message = %s, len = %d\n", buffer, strlen(buffer));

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
			 * Testovací IODA postupně přepne všechny napájecí větve
			 * a změří si napětí na měřicím pinu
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

			}

		}

		msg_flag_garfield = false;
	}

	if(usr_btn_flag){

		connector_garfield.write("TK3G:btn=1");

		usr_btn_flag = 0;
	}

}

void incomming_msg_yoda(void){
	pc.printf("rcvd msg yoda\n");
	msg_flag_yoda = true;
}

void incomming_msg_garfield(void){
	pc.printf("rcvd msg garfield\n");
	msg_flag_garfield = true;
}

void usr_btn_rise(){
	usr_btn_flag = true;
}

