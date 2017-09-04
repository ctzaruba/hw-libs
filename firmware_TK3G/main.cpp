/*
 *
 * FIRMWARE URČENÝ DO TESTOVACÍHO KITU PRO YODAG3E
 *
 */

#include "byzance.h"
#include "Connector.h"
#include "TCA6424A.h"
#include "TK3G.h"

#define	MADARSKA_KONSTANTA_VOLT 58

#define	MADARSKA_KONSTANTA_CURR_POE_ACT (float)162.0
#define	MADARSKA_KONSTANTA_CURR_POE_PAS (float)162.0
#define	MADARSKA_KONSTANTA_CURR_USB_PWR (float)1620.0
#define	MADARSKA_KONSTANTA_CURR_EXT_PWR (float)162.0

// LED has common cathode => inverted logic
#define LED_STATE_ON	0
#define LED_STATE_OFF	1

Serial		garfield(PC_6, PC_7); // tx, rx
Serial		yoda(PB_6, PB_7); // tx, rx
Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

Connector	connector_yoda(&yoda);
Connector	connector_garfield(&garfield);

InterruptIn usrBtn(USR);

/*
 * LEDky
 */
DigitalOut led1(X03);
DigitalOut led2(Y17);
DigitalOut led3(Y18);
DigitalOut led4(Y23);
DigitalOut led5(Y16);
DigitalOut led6(Y15);

DigitalOut ledRed(LED_RED);
DigitalOut ledGreen(LED_GREEN);
DigitalOut ledBlue(LED_BLUE);

DigitalOut dut_rst(X02);

/*
 * přepínač DIP
 */
// swapped from schematics
DigitalIn dip1(Y08);
DigitalIn dip2(Y07);
DigitalIn dip3(Y06);
DigitalIn dip4(Y05);
DigitalIn dip5(Y04);
DigitalIn dip6(Y03);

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
AnalogIn meas_poe_act(X05);
AnalogIn meas_poe_pas(X04);
AnalogIn meas_usb_pwr(X00);
AnalogIn meas_ext_pwr(X01);

/*
 * Power source enable pins
 * correspond to current measuring pins
 */
DigitalOut pwr_poe_act_en(X08);
DigitalOut pwr_poe_pas_en(X09);
DigitalOut pwr_usb_pwr_en(X10);
DigitalOut pwr_ext_pwr_en(X11);

/*
 * Tester object
 */
TK3G tk3g_tester;


#define BUFFER_SIZE 128

bool msg_flag_yoda;
char msg_yoda[BUFFER_SIZE];

bool msg_flag_garfield;
char msg_garfield[BUFFER_SIZE];

char buffer[BUFFER_SIZE];

int rc = 0;

bool usr_btn_flag = 0;

Timer t;

char buff_x[64];
char buff_y[64];
char buff_z[64];

/*
 * function prototypes
 */
void	incomming_msg_yoda(void);
void	incomming_msg_garfield(void);
float	meas_vbus_volt(void);
float	meas_3v3_volt(void);

float meas_poe_act_curr();
float meas_poe_pas_curr();
float meas_usb_pwr_curr();
float meas_ext_pwr_curr();

void usr_btn_rise();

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

    connector_garfield.write("TK3G:ready\r\n\r\n\n");

    t.start();

    rc = tk3g_tester.init();
	if(rc){
		ledRed = 0;
		while(1){
			pc.printf("expander1 connection failed!!!\n");
			Thread::wait(1000);
			ledRed != ledRed;
		}
	}

    //pwr_ext_pwr_en = 1;
    //pwr_usb_pwr_en = 1;
    //pwr_poe_pas_en = 1;
    //pwr_poe_act_en = 0;

    dut_rst			= 1;


}

void loop(){

	if(t.read_ms()>1000){

	    /*
	     * measure current
	     */
	    pc.printf("ext_pwr_curr=%f\n", meas_ext_pwr_curr());
	    pc.printf("usb_pwr_curr=%f\n", meas_usb_pwr_curr());
	    pc.printf("poe_pas_curr=%f\n", meas_poe_pas_curr());
	    pc.printf("poe_act_curr=%f\n", meas_poe_act_curr());

	    pc.printf("dip1=%d\n", !dip1.read());
	    pc.printf("dip2=%d\n", !dip2.read());
	    pc.printf("dip3=%d\n", !dip3.read());
	    pc.printf("dip4=%d\n", !dip4.read());
	    pc.printf("dip5=%d\n", !dip5.read());
	    pc.printf("dip6=%d\n", !dip6.read());

	    led1 = !led1;
	    led2 = !led2;
	    led3 = !led3;
	    led4 = !led4;
	    led5 = !led5;
	    led6 = !led6;

	    t.reset();

	    connector_garfield.write("just a test\n");
	}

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


			} else if(strcmp(buffer, "restart")==0){

				connector_garfield.write("TK3G:ok\n");

			/*
			 * Testovací IODA postupně přepne všechny napájecí větve
			 * a změří si napětí na měřicím pinu
			 */
			} else if(strcmp(buffer, "meas_pwr")==0){

				float	tmp;
				char	tmp_buff[32];
				char	response[512];

				strcpy(response, "TK3G:");

				// POE active
				pwr_poe_act_en = 1;
				Thread::wait(100);
				tmp = meas_vbus_volt();
				sprintf(tmp_buff, "poe_act_vbus=%3.3f;", tmp);
				strcat(response, tmp_buff);
				tmp = meas_3v3_volt();
				sprintf(tmp_buff, "poe_act_3v3=%3.3f;", tmp);
				strcat(response, tmp_buff);
				tmp = meas_poe_act_curr();
				sprintf(tmp_buff, "poe_act_curr=%3.3f;", tmp);
				strcat(response, tmp_buff);
				pwr_poe_act_en = 0;

				// POE passive
				pwr_poe_pas_en = 1;
				Thread::wait(100);
				tmp = meas_vbus_volt();
				sprintf(tmp_buff, "poe_pas_vbus=%3.3f;", tmp);
				strcat(response, tmp_buff);
				tmp = meas_3v3_volt();
				sprintf(tmp_buff, "poe_pas_3v3=%3.3f;", tmp);
				strcat(response, tmp_buff);
				tmp = meas_poe_pas_curr();
				sprintf(tmp_buff, "poe_pas_curr=%3.3f;", tmp);
				strcat(response, tmp_buff);
				pwr_poe_pas_en = 0;

				// PWR external
				pwr_ext_pwr_en = 1;
				Thread::wait(100);
				tmp = meas_vbus_volt();
				sprintf(tmp_buff, "ext_pwr_vbus=%3.3f;", tmp);
				strcat(response, tmp_buff);
				tmp = meas_3v3_volt();
				sprintf(tmp_buff, "ext_pwr_3v3=%3.3f;", tmp);
				strcat(response, tmp_buff);
				tmp = meas_ext_pwr_curr();
				sprintf(tmp_buff, "ext_pwr_curr=%3.3f;", tmp);
				strcat(response, tmp_buff);
				pwr_ext_pwr_en = 0;

				// PWR usb
				pwr_usb_pwr_en = 1;
				Thread::wait(100);
				tmp = meas_vbus_volt();
				sprintf(tmp_buff, "usb_pwr_vbus=%3.3f;", tmp);
				strcat(response, tmp_buff);
				tmp = meas_3v3_volt();
				sprintf(tmp_buff, "usb_pwr_3v3=%3.3f;", tmp);
				strcat(response, tmp_buff);
				tmp = meas_usb_pwr_curr();
				sprintf(buffer, "usb_pwr_curr=%3.3f;", tmp);
				strcat(tmp_buff, tmp_buff);
				pwr_usb_pwr_en = 0;

				strcat(response, "\n");

				connector_garfield.write(response);

			} else if(strcmp(buffer, "meas_pins")==0){



			} else if(strcmp(buffer, "yoda_restart")){

				/*
				 * DUT_RST = 0
				 * Thread_wait(10)
				 * DUT_RST = 1
				 */

			} else if(strcmp(buffer, "yoda_bootloader")){

				/*
				 * DUT_USR = 1
				 * DUT_RST = 0
				 * Thread_wait(10)
				 * DUT_RST = 1
				 * Thread_wait(3000);
				 * DUT_RST = 0;
				 */

			}

		}

		msg_flag_garfield = false;
	}

	if(usr_btn_flag){

		connector_garfield.write("TK3G:btn_pressed\n");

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

float meas_vbus_volt(void){
	return meas_vbus.read()*MADARSKA_KONSTANTA_VOLT;
}

float meas_3v3_volt(void){
	return meas_3v3.read()*MADARSKA_KONSTANTA_VOLT;
}

float meas_poe_act_curr(){
	pc.printf("meas_poe_act_raw=%f\n", meas_poe_act.read());
	return meas_poe_act.read()*MADARSKA_KONSTANTA_CURR_POE_ACT;
}

float meas_poe_pas_curr(){
	pc.printf("meas_poe_pas_raw=%f\n", meas_poe_pas.read());
	return meas_poe_pas.read()*MADARSKA_KONSTANTA_CURR_POE_PAS;
}

float meas_usb_pwr_curr(){
	pc.printf("meas_usb_pwr_raw=%f\n", meas_usb_pwr.read());
	return meas_usb_pwr.read()*MADARSKA_KONSTANTA_CURR_USB_PWR;
}

float meas_ext_pwr_curr(){
	pc.printf("meas_ext_pwr_raw=%f\n", meas_ext_pwr.read());
	return meas_ext_pwr.read()*MADARSKA_KONSTANTA_CURR_EXT_PWR;
}

void usr_btn_rise(){
	usr_btn_flag = true;
}

