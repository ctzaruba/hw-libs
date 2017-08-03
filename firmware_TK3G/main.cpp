/*
 *
 * FIRMWARE URČENÝ DO TESTOVACÍHO KITU PRO YODAG3E
 *
 */

#include "byzance.h"
#include "Connector.h"

Serial		garfield(PC_6, PC_7); // tx, rx
Serial		yoda(PB_6, PB_7); // tx, rx
Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

Connector	connector_yoda(&yoda);
Connector	connector_garfield(&garfield);

#define BUFFER_SIZE 128

bool msg_flag_yoda;
char msg_yoda[BUFFER_SIZE];

bool msg_flag_garfield;
char msg_garfield[BUFFER_SIZE];

int rc = 0;

void incomming_msg_yoda(void);
void incomming_msg_garfield(void);

void pre_init(){

	ByzanceLogger::init(&pc);

	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

	pc.baud(115200);
}

void init(){

    pc.printf("FIRMWARE TK3G\n");

    connector_yoda.attach_incomming(&incomming_msg_yoda);
    connector_garfield.attach_incomming(&incomming_msg_garfield);

}

void loop(){

	/*
	 * Messages from tested yoda to garfield
	 */
	if(msg_flag_yoda){

		rc = connector_yoda.read(msg_yoda);
		pc.printf("msg from yoda (%d) = %s\n", rc, msg_yoda);

		/*
		 *
		 *//// pass pong command to garfield
		//if(strcmp(msg_yoda, "ping")==0){
			connector_garfield.write(msg_yoda);
		//}

		msg_flag_yoda = false;
	}

	/*
	 * Messages from garfield to
	 * - testing yoda TK3G
	 * - tested yoda YODA
	 */
	if(msg_flag_garfield){

		rc = connector_garfield.read(msg_garfield);
		pc.printf("msg from garfield (%d) = %s\n", rc, msg_garfield);

		// message for yoda
		if(strncmp(msg_garfield, "YODA", 4)==0){

			memset(msg_yoda, '0x00', BUFFER_SIZE);

			// remove prefix YODA
			strcpy(msg_yoda, msg_garfield+4);

			// append newline char to message
			strcat(msg_yoda, "\n");

			// pass to yoda interface
			connector_yoda.write(msg_yoda);

		} else if (strncmp(msg_garfield, "TK3G", 4)==0){

		}


		// pass ping command to tested yoda
		if(strcmp(msg_garfield, "YODA:ping")==0){
			pc.printf("sending pin to yoda\n");
			connector_yoda.write(msg_garfield);
		}

		msg_flag_garfield = false;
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
