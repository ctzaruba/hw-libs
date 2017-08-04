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

DigitalOut led1(Y15);
DigitalOut led2(Y16);
DigitalOut led3(Y17);
DigitalOut led4(Y18);
DigitalOut led5(Y23);
DigitalOut led6(Y24);
DigitalOut led7(Y25);
DigitalOut led8(Y26);

DigitalIn dip1(Y03);
DigitalIn dip2(Y04);
DigitalIn dip3(Y05);
DigitalIn dip4(Y06);
DigitalIn dip5(Y07);
DigitalIn dip6(Y08);

#define BUFFER_SIZE 128

bool msg_flag_yoda;
char msg_yoda[BUFFER_SIZE];

bool msg_flag_garfield;
char msg_garfield[BUFFER_SIZE];

char buffer[BUFFER_SIZE];

int rc = 0;

void incomming_msg_yoda(void);
void incomming_msg_garfield(void);

typedef enum : unsigned char {
	TYPE_TK3G,
	TYPE_YODA
} type_t;

type_t type;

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

		sprintf(buffer, "YODA:%s\n", msg_yoda);

		connector_garfield.write(buffer);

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

			type = TYPE_YODA;

		} else if (strncmp(msg_garfield, "TK3G", 4)==0){

			type = TYPE_TK3G;

		}

		memset(buffer, 0x00 , BUFFER_SIZE);

		// remove prefix
		strcpy(buffer, msg_garfield+5);


		pc.printf("len = %d, msg = %s", strlen(buffer), buffer);

		if(type==TYPE_YODA){

			// append newline char to message
			strcat(buffer, "\n");

			// pass to yoda interface
			connector_yoda.write(buffer);

		} else if (type==TYPE_TK3G){

			pc.printf("TK3G message = %s, len = %d", buffer, strlen(buffer));

			Thread::wait(100);

			// message for TK3G
			if(strcmp(buffer, "ping")==0){

				connector_garfield.write("TK3G:ok\n");

			} else if(strcmp(buffer, "bootloader")==0){

				connector_garfield.write("TK3G:ok\n");

			} else if(strcmp(buffer, "restart")==0){

				connector_garfield.write("TK3G:ok\n");

			}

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
