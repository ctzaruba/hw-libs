/*
 *
 * FIRMWARE URCENY DO TESTOVANE IODAG3E desky (DUT)
 *
 */

/*
 *
 */
#include "byzance.h"
#include "Connector.h"

// LED has common cathode => inverted logic
#define LED_STATE_ON	0
#define LED_STATE_OFF	1

/*
 * constructors
 */

Serial		tester(Y00, Y01); // tx, rx

Serial		dbg(Y10, Y09); // tx, rx

Connector	connector(&tester);

#define NUMBER_OF_TESTED_PINS	39

DigitalOut* pinset[NUMBER_OF_TESTED_PINS];

bool msg_flag;
char msg[128];

DigitalOut ledRed(LED_RED);
DigitalOut ledGreen(LED_GREEN);
DigitalOut ledBlue(LED_BLUE);

/*
 * function prototypes
 */
void pins(bool level);
void incomming_msg(void);

Timer t;

void pre_init(){
	Byzance::led_module(false);

    ledRed		= LED_STATE_ON;
    ledGreen	= LED_STATE_ON;
    ledBlue		= LED_STATE_ON;
    ThisThread::sleep_for(100);
    ledRed		= LED_STATE_OFF;
	ledGreen	= LED_STATE_OFF;
	ledBlue		= LED_STATE_OFF;

	ByzanceLogger::init(&dbg);

	ByzanceLogger::set_level(DEBUG_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

	dbg.baud(115200);
}

void init(){

	pinset[0] = new DigitalOut(X00);
	pinset[1] = new DigitalOut(X01);
	pinset[2] = new DigitalOut(X02);
	pinset[3] = new DigitalOut(X03);
	pinset[4] = new DigitalOut(X04);
	pinset[5] = new DigitalOut(X05);
	pinset[6] = new DigitalOut(X06);
	pinset[7] = new DigitalOut(X07);
	pinset[8] = new DigitalOut(X08);
	pinset[9] = new DigitalOut(X09);
	pinset[10] = new DigitalOut(X10);
	pinset[11] = new DigitalOut(X11);
	pinset[12] = new DigitalOut(X12);
	pinset[13] = new DigitalOut(X13);
	pinset[14] = new DigitalOut(X14);
	pinset[15] = new DigitalOut(X15);

	// Y00, Y01 - debug serial
	pinset[16] = new DigitalOut(Y02);
	pinset[17] = new DigitalOut(Y03);
	pinset[18] = new DigitalOut(Y04);
	pinset[19] = new DigitalOut(Y05);
	pinset[20] = new DigitalOut(Y06);
	pinset[21] = new DigitalOut(Y07);
	pinset[22] = new DigitalOut(Y08);
	// Y09, Y10 - communication serial
	pinset[23] = new DigitalOut(Y11);
	pinset[24] = new DigitalOut(Y12);
	pinset[25] = new DigitalOut(Y13);
	pinset[26] = new DigitalOut(Y14);
	pinset[27] = new DigitalOut(Y15);
	pinset[28] = new DigitalOut(Y16);
	pinset[29] = new DigitalOut(Y17);
	pinset[30] = new DigitalOut(Y18);
	pinset[31] = new DigitalOut(Y19);
	pinset[32] = new DigitalOut(Y20);
	pinset[33] = new DigitalOut(Y21);
	pinset[34] = new DigitalOut(Y22);
	pinset[35] = new DigitalOut(Y23);
	pinset[36] = new DigitalOut(Y24);
	pinset[37] = new DigitalOut(Y25);
	pinset[38] = new DigitalOut(Y26);

	dbg.printf("FIRMWARE TEST_3GE\n");

	connector.attach_incomming(&incomming_msg);

    connector.write("ready");

	t.start();

}

void loop(){
	/*
	dbg.printf("Hello world from tested ioda debug\n");
	ThisThread::sleep_for(1000);
	*/

	if(t.read_ms()>1000){
		ledRed		=! ledRed;
		ledGreen	=! ledGreen;
		ledBlue		=! ledBlue;
		//dbg.printf("Hello world from tested ioda debug\n");
		//connector.write("test connector\n");
		//ThisThread::sleep_for(100);
		t.reset();
	}

	if(msg_flag){
		int rc = 0;

		rc = connector.read(msg);
		dbg.printf("msg (%d) = %s\n", rc, msg);
		//ThisThread::sleep_for(100);

		if(strcmp(msg, "ping")==0){
			dbg.printf("ping rcvd\n");
			connector.write("ping=ok\n");
		}

		if(strcmp(msg, "pins_up")==0){
			pins(true);
			connector.write("pins_up=ok\n");
		}

		if(strcmp(msg, "pins_down")==0){
			pins(false);
			connector.write("pins_down=ok\n");
		}
		msg_flag = false;
	}
}

void incomming_msg(void){
	dbg.printf("rcvd msg\n");
	msg_flag = true;
}

void pins(bool level){

	for(uint8_t i = 0; i<NUMBER_OF_TESTED_PINS; i++){
		*pinset[i] = level;
	}
}
