#include "byzance.h"
#include "RollerDrive.h"


//PCA9536 expander(X07,X06);

RollerDrive roller;

DigitalIn btn_stop(Y15);
DigitalIn btn_back(Y17);

DigitalOut ul3(Y14);
DigitalOut ul2(Y13);
DigitalOut ul1(Y12);

//initiate AM2302 sensor
//DHT sensor(X10, AM2302);

int err;
#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif


void pre_init(){

#if BYZANCE_OVER_USB
	ByzanceLogger::init(&usb);
#else
	ByzanceLogger::init(&pc);
	pc.baud(115200);
#endif
	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);
}


void init(){
#if BYZANCE_OVER_USB
	usb.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	usb.printf("Waiting for init...\n");
	usb.printf("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
#else
    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Waiting for init...\n");
	pc.printf("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
#endif
	//printf("setting output returned %d\n",expander.set_all_outputs());;

	Thread::wait(1000);

}




bool dir = false;
bool stop = false;
uint16_t cntr = 0;

void loop(){
	Thread::wait(250);
	cntr++;

	  //pc.printf("\ncntr=%d (stop=%d, dir=%d)\n", cntr, btn_stop.read(), btn_back.read());


	// FUNKCNI kod "tam a zpet" s ovladani spinaci na kabelu, bez svetelneho senzoru.
	// Prikaz z tlacitka "stop"
	if(!btn_stop){
		ul1 = 0;
		ul2 = 0;
		ul3 = 1;

		cntr = 0;
		pc.printf("stop() - bnt - STOP STOP\n");
		roller.stop();
		return;
	}

	// Zmena smeru z tlacitka
	if(!btn_back){
		pc.printf("dir = !dir - bnt\n");
		dir = !dir;
	}



	// Zpocatku netocim motorem
	if(cntr < 12){
		ul1 = 0;
		ul2 = 0;
		ul3 = 1;
		pc.printf("stop() - cntr\n");
		roller.stop();
		return;
	}

	// Toceni podle aktualniho smeru
	if(dir){
		ul1 = 1;
		ul2 = 0;
		ul3 = 0;
		roller.run_forward();

		pc.printf("run_forward();\n");
	}else {
		ul1 = 0;
		ul2 = 1;
		ul3 = 0;
		roller.run_backward();
		pc.printf("run_backward();\n");
	}

	// Zmena smeru pravidelne
	if(cntr > 30){
		dir = !dir;
		cntr = 0;
		pc.printf("cntr > 45\n");
	}



	/*roller.run_backward();
	Thread::wait(6000);

	roller.stop();
	Thread::wait(3000);

	roller.run_forward();
	Thread::wait(6000);

	roller.stop();
	Thread::wait(3000);*/
}



