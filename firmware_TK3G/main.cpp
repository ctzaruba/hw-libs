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

#define	MADARSKA_KONSTANTA_VOLT 58

#define	MADARSKA_KONSTANTA_CURR_POE_ACT 58
#define	MADARSKA_KONSTANTA_CURR_POE_PAS 58
#define	MADARSKA_KONSTANTA_CURR_USB_PWR 58
#define	MADARSKA_KONSTANTA_CURR_EXT_PWR 58

/*
 * LEDky
 */
DigitalOut led1(Y15);
DigitalOut led2(Y16);
DigitalOut led3(Y17);
DigitalOut led4(Y18);
DigitalOut led5(Y23);
DigitalOut led6(Y24);
DigitalOut led7(Y25);
DigitalOut led8(Y26);

/*
 * přepínač DIP
 */
DigitalIn dip1(Y03);
DigitalIn dip2(Y04);
DigitalIn dip3(Y05);
DigitalIn dip4(Y06);
DigitalIn dip5(Y07);
DigitalIn dip6(Y08);

/*
 * napojeno na testovaného IODU do místa, kde se sbíhají všechny napájecí napětí
 */
AnalogIn meas_vbus(Y19);

/*
 * napojeno na testovaného IODU do místa za stabilizátor, kde by mělo být 3V3
 */
AnalogIn meas_3v3(Y22);

/*
 * Current measuring pins for individual power sources
 * correspond to power source enable pins
 *
 */
AnalogIn meas_poe_act(X00);
AnalogIn meas_poe_pas(X01);
AnalogIn meas_usb_pwr(X04);
AnalogIn meas_ext_pwr(X05);

/*
 * Power source enable pins
 * correspond to current measuring pins
 */
DigitalOut pwr_poe_act_en(X08);
DigitalOut pwr_poe_pas_en(X09);
DigitalOut pwr_usb_pwr_en(X10);
DigitalOut pwr_ext_pwr_en(X11);


#define BUFFER_SIZE 128

bool msg_flag_yoda;
char msg_yoda[BUFFER_SIZE];

bool msg_flag_garfield;
char msg_garfield[BUFFER_SIZE];

char buffer[BUFFER_SIZE];

int rc = 0;

void	incomming_msg_yoda(void);
void	incomming_msg_garfield(void);
float	meas_vbus_volt(void);
float	meas_3v3_volt(void);

float meas_poe_act_curr();
float meas_poe_pas_curr();
float meas_usb_pwr_curr();
float meas_ext_pwr_curr();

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


			/*
			 * Testovací IODA postupně přepne všechny napájecí větve
			 * a změří si napětí na měřicím pinu
			 */
			} else if(strcmp(buffer, "meas_pwr")==0){

				float	tmp;
				char	buffer[32];
				char	response[512];

				strcpy(response, "TK3G:");

				// POE active
				pwr_poe_act_en = 1;
				Thread::wait(100);
				tmp = meas_vbus_volt();
				sprintf(buffer, "poe_act_vbus=%3.3f;", tmp);
				strcat(response, buffer);
				tmp = meas_3v3_volt();
				sprintf(buffer, "poe_act_3v3=%3.3f;", tmp);
				strcat(response, buffer);
				tmp = meas_poe_act_curr();
				sprintf(buffer, "poe_act_curr=%3.3f;", tmp);
				strcat(response, buffer);
				pwr_poe_act_en = 0;

				// POE passive
				pwr_poe_pas_en = 1;
				Thread::wait(100);
				tmp = meas_vbus_volt();
				sprintf(buffer, "poe_pas_vbus=%3.3f;", tmp);
				strcat(response, buffer);
				tmp = meas_3v3_volt();
				sprintf(buffer, "poe_pas_3v3=%3.3f;", tmp);
				strcat(response, buffer);
				tmp = meas_poe_pas_curr();
				sprintf(buffer, "poe_pas_curr=%3.3f;", tmp);
				strcat(response, buffer);
				pwr_poe_pas_en = 0;

				// PWR external
				pwr_ext_pwr_en = 1;
				Thread::wait(100);
				tmp = meas_vbus_volt();
				sprintf(buffer, "ext_pwr_vbus=%3.3f;", tmp);
				strcat(response, buffer);
				tmp = meas_3v3_volt();
				sprintf(buffer, "ext_pwr_3v3=%3.3f;", tmp);
				strcat(response, buffer);
				tmp = meas_ext_pwr_curr();
				sprintf(buffer, "ext_pwr_curr=%3.3f;", tmp);
				strcat(response, buffer);
				pwr_ext_pwr_en = 0;

				// PWR usb
				pwr_usb_pwr_en = 1;
				Thread::wait(100);
				tmp = meas_vbus_volt();
				sprintf(buffer, "usb_pwr_vbus=%3.3f;", tmp);
				strcat(response, buffer);
				tmp = meas_3v3_volt();
				sprintf(buffer, "usb_pwr_3v3=%3.3f;", tmp);
				strcat(response, buffer);
				tmp = meas_usb_pwr_curr();
				sprintf(buffer, "usb_pwr_curr=%3.3f;", tmp);
				strcat(response, buffer);
				pwr_usb_pwr_en = 0;

				strcat(response, "\n");

				connector_garfield.write(response);

			} else if(strcmp(buffer, "pwr")==0){

				/*
				pwr_poe_act_en = 1;
				pwr_poe_pas_en(X09);
				pwr_usb_pwr_en(X10);
				pwr_ext_pwr_en(X11);
				*/

			} else if(strcmp(buffer, "current")==0){



			} else if(strcmp(buffer, "pins_measure")){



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

float meas_vbus_volt(void){
	return meas_vbus.read()*MADARSKA_KONSTANTA_VOLT;
}

float meas_3v3_volt(void){
	return meas_3v3.read()*MADARSKA_KONSTANTA_VOLT;
}

float meas_poe_act_curr(){
	return meas_poe_act.read()*MADARSKA_KONSTANTA_CURR_POE_ACT;
}

float meas_poe_pas_curr(){
	return meas_poe_pas.read()*MADARSKA_KONSTANTA_CURR_POE_PAS;
}

float meas_usb_pwr_curr(){
	return meas_usb_pwr.read()*MADARSKA_KONSTANTA_CURR_USB_PWR;
}

float meas_ext_pwr_curr(){
	return meas_ext_pwr.read()*MADARSKA_KONSTANTA_CURR_EXT_PWR;
}
