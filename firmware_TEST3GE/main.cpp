/*
 *
 * FIRMWARE URČENÝ DO testované YODAG3E desky
 *
 */

/*
 *
 */
#include "byzance.h"
#include "Connector.h"

/*
 * constructors
 */
Serial		tester(PB_6, PB_7); // tx, rx
Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

Connector	connector(&tester);

DigitalOut conn_x00(X01);
DigitalOut conn_x01(X02);
DigitalOut conn_x02(X03);
DigitalOut conn_x03(X04);
DigitalOut conn_x04(X05);
DigitalOut conn_x05(X06);
DigitalOut conn_x06(X07);
DigitalOut conn_x07(X08);
DigitalOut conn_x08(X08);
DigitalOut conn_x09(X09);
DigitalOut conn_x10(X10);
DigitalOut conn_x11(X11);
DigitalOut conn_x12(X12);
DigitalOut conn_x13(X13);
DigitalOut conn_x14(X14);
DigitalOut conn_x15(X15);

// Y00 and Y01 - SERIAL_TX, SERIAL_RX
DigitalOut conn_y02(Y02);
DigitalOut conn_y03(Y03);
DigitalOut conn_y04(Y04);
DigitalOut conn_y05(Y05);
DigitalOut conn_y06(Y06);
DigitalOut conn_y07(Y07);
DigitalOut conn_y08(Y08);
DigitalOut conn_y09(Y09);
DigitalOut conn_y10(Y10);
DigitalOut conn_y11(Y11);
DigitalOut conn_y12(Y12);

DigitalOut conn_y13(Y13);
DigitalOut conn_y14(Y14);
DigitalOut conn_y15(Y15);
DigitalOut conn_y16(Y16);
DigitalOut conn_y17(Y17);
DigitalOut conn_y18(Y18);
DigitalOut conn_y19(Y19);
DigitalOut conn_y20(Y20);
DigitalOut conn_y21(Y21);
DigitalOut conn_y22(Y22);
DigitalOut conn_y23(Y23);
DigitalOut conn_y24(Y24);
DigitalOut conn_y25(Y25);
DigitalOut conn_y26(Y26);

bool msg_flag;
char msg[128];

/*
 * function prototypes
 */
void pins(bool level);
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
			pins(true);
			connector.write("ok\n");
		}

		if(strcmp(msg, "pins_down")==0){
			pins(false);
			connector.write("ok\n");
		}

		msg_flag = false;
	}

}

void incomming_msg(void){
	pc.printf("rcvd msg\n");
	msg_flag = true;
}

void pins(bool level){

	conn_x00 = level;
	conn_x01 = level;
	conn_x02 = level;
	conn_x03 = level;
	conn_x04 = level;
	conn_x05 = level;
	conn_x06 = level;
	conn_x07 = level;
	conn_x08 = level;
	conn_x09 = level;
	conn_x10 = level;
	conn_x11 = level;
	conn_x12 = level;
	conn_x13 = level;
	conn_x14 = level;
	conn_x15 = level;

	conn_y02 = level;
	conn_y03 = level;
	conn_y04 = level;
	conn_y05 = level;
	conn_y06 = level;
	conn_y07 = level;
	conn_y08 = level;
	conn_y09 = level;
	conn_y10 = level;
	conn_y11 = level;
	conn_y12 = level;

	conn_y13 = level;
	conn_y14 = level;
	conn_y15 = level;
	conn_y16 = level;
	conn_y17 = level;
	conn_y18 = level;
	conn_y19 = level;
	conn_y20 = level;
	conn_y21 = level;
	conn_y22 = level;
	conn_y23 = level;
	conn_y24 = level;
	conn_y25 = level;
	conn_y26 = level;

}
