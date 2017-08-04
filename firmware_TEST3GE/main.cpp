/*
 *
 * FIRMWARE URČENÝ DO testované YODAG3E desky
 *
 */

#include "byzance.h"
#include "Connector.h"

Serial		tester(PB_6, PB_7); // tx, rx
Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

Connector	connector(&tester);

bool msg_flag;
char msg[128];


void incomming_msg(void);

void pre_init(){

	ByzanceLogger::init(&pc);

	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

	pc.baud(115200);
}

void init(){

	pc.printf("FIRMWARE TEST_3GE\n");
	connector.attach_incomming(&incomming_msg);

}

void loop(){

	if(msg_flag){

		int rc = 0;

		rc = connector.read(msg);
		pc.printf("msg (%d) = %s\n", rc, msg);

		Thread::wait(100);

		if(strcmp(msg, "ping")==0){
			pc.printf("ping rcvd\n");
			connector.write("ok\n");
		}

		if(strcmp(msg, "pins_up")==0){
			connector.write("ok\n");
		}

		if(strcmp(msg, "pins_down")==0){
			connector.write("ok\n");
		}

		msg_flag = false;
	}

}

void incomming_msg(void){
	pc.printf("rcvd msg\n");
	msg_flag = true;
}
