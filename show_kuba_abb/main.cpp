#include "byzance.h"
#include "ms5637.h"

//initiate I2C for MS5637
ms5637 ms(X13, X15);
DigitalIn bt(X08);
DigitalOut L1(X10);		//green
DigitalOut L2(X07);		//yellow
DigitalOut L3(X05);		//red
//to blocko
ANALOG_OUTPUT(temperature);	//float - temperature
ANALOG_OUTPUT(pressure);	//float pressure
DIGITAL_INPUT(LED_RED,{		//switch yellow diode
		L3=value;
})

DIGITAL_INPUT(LED_YELLOW,{	//switch red diode
		L2=value;
})

DIGITAL_OUTPUT(btn);

int err;
#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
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

void bt_cb(){
	L2=!L2;
}

void init(){
#if BYZANCE_OVER_USB
	usb.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	usb.printf("Version = %c%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
	usb.printf("Waiting for init...\n");
	usb.printf("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
#else
    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Version = %c%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
    pc.printf("Waiting for init...\n");
	pc.printf("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
#endif

	ms.cmd_reset();	// reset MS5637
	L1=0;
	L2=0;
	L3=0;
	bt.mode(PullUp);


}

void loop(){
	/*
	 * reading data from  MS5637
	 * pressure and temperature
	 */
	static uint8_t last_bt=bt,i=0;
	i++;
	if(i%10==0){		//blink green every 200ms
		L1=!L1;
	}
	if(i%50==0){		//measure temp and pressure very 1s
		float t = ms.calcTemp();
		float p = ms.calcPressure();
		float h=-1;
		temperature(t);		//send it to blocko
		pressure(p);
		printf("ms5637: t = %2.2f\t p = %4.f\n", t,p,h);
	}
	if(last_bt!=bt){
		if(last_bt==1){
			//L2=!L2;
			btn(0);	//button pushed down
		}else{
			btn(1);		//button rised
		}
		last_bt=bt;
	}
    Thread::wait(20);
}



