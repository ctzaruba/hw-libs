#include "byzance.h"
#define cas 10
#define max 44
#define min 12
#define dobaSignalu 20
#define signal 10

DigitalOut led_red(X08);
DigitalOut led_green(X09);
DigitalOut led_orange(X10);

USBSerial pc(0x1f00, 0x2012, 0x0001, false);

float measure_distance();

float measured_distance = 160;

//Timer zamoreni;
Timeout	timeout;
Timer	timer_clovek;

#define SRANI_TIMEOUT		90 		// sec
#define ZAMORENI_TIMEOUT	300		// sec
#define ODMORENI_TIMEOUT	300		// sec

bool clovek_vevnitr;
bool zamoreno;

bool clovek_vesel  = false;
bool clovek_odesel = false;

enum stav_vevnitr_enum {
	STAV_NONE,
	STAV_CHCANI,
	STAV_SRANI
};

ANALOG_OUTPUT(vzdalenostShitMastra);

DIGITAL_OUTPUT(sraniAktivni);
DIGITAL_OUTPUT(chcaniAktivni);
DIGITAL_OUTPUT(zamoreni);


void odmoreni(){

	zamoreno = false;
	led_orange=1;
	pc.printf("odmoreno\n");
	Console::info("odmoreno");

	// zde pridat vystup o ukonceni odmoreni
	zamoreni(0);

}

stav_vevnitr_enum stav_vevnitr;

void init(){
	led_green=1;
	led_red=1;
	led_orange=1;
	odmoreni();

	stav_vevnitr = STAV_NONE;

}

#define FILT_COEFF 0.2

void loop(){
	float actual_val = measure_distance();
	measured_distance = FILT_COEFF*actual_val+(1-FILT_COEFF)*measured_distance;
	pc.printf("measured %f filtered %f\n",actual_val,measured_distance);

	pc.printf("distance = %f\n", measured_distance);
	Console::info("distance = %f", measured_distance);

	// send filtered distance to blocko
	vzdalenostShitMastra(measured_distance);

	// zjisti se, jestli je nekdo v mistnosti, nebo ne
	if(measured_distance>150){
		clovek_vevnitr = false;
	} else {
		clovek_vevnitr = true;
	}

	static bool praclovek_vevnitr = clovek_vevnitr;

	if(praclovek_vevnitr!=clovek_vevnitr){
		if(clovek_vevnitr){
			clovek_vesel	= true;
			clovek_odesel	= false;

		} else {
			clovek_vesel	= false;
			clovek_odesel	= true;
		}
	}

	praclovek_vevnitr = clovek_vevnitr;


	if(clovek_vesel){
		led_red=0;
		led_green=1;
		pc.printf("clovek_vesel\n", measured_distance);
		Console::info("clovek_vesel", measured_distance);

		timer_clovek.start();
		clovek_vesel = false;

		stav_vevnitr = STAV_CHCANI;

		// zde pridat vystup o tom, ze clovek vesel
		chcaniAktivni(1);
		sraniAktivni(0);
	}

	// clovek doted chcal a je tam dlouho -> chcani se zmenilo na srani
	if((stav_vevnitr==STAV_CHCANI)&&(timer_clovek.read()>SRANI_TIMEOUT)){

		stav_vevnitr = STAV_SRANI;
		// zde pridat vystup o tom, ze clovek zmenil chcani na srani
		chcaniAktivni(0);
		sraniAktivni(1);
	}

	if(clovek_odesel){
		led_red=1;
		led_green=0;
		// sral dlouho
		if(timer_clovek.read()>SRANI_TIMEOUT){

			pc.printf("clovek_odesel a sral dlouho -> zapina se odmoreni\n");
			Console::info("clovek_odesel a sral dlouho -> zapina se odmoreni");
			led_orange=0;

			// zde pridat vystup o startu odmoreni
			zamoreni(1);

			timeout.attach(&odmoreni, ODMORENI_TIMEOUT);


		// sral kratce = chcal
		} else {

			pc.printf("clovek_odesel a chcal\n");
			Console::info("clovek_odesel a chcal");

		}

		timer_clovek.stop();
		timer_clovek.reset();

		// zde pridat vystup o tom, ze clovek odesel

		clovek_odesel = false;

		stav_vevnitr = STAV_NONE;

	}

	ThisThread::sleep_for(1000);

}

float measure_distance(){

	DigitalOut trigger(X02);
	DigitalIn  echo(X03);

	Timer sonar;

	float dist = 0;
	float i=0;

	// 10 us pulse
	trigger = 1;
	wait_us(10.0);
	trigger = 0;

	while (echo==0) {};
	sonar.reset();
	sonar.start();
	while (echo==1) {};
	sonar.stop();
	dist = (sonar.read_us())/58.0;

	if((int)dist>250){
		pc.printf("out of range >250\n");
		dist = 0;
		//return dist;
	}

	if((int)dist<10){
		pc.printf("out of range < 10\n");
		dist = 0;
		//return dist;
	}

	return dist;

}
