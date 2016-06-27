#include "main.h"


DigitalOut 		red(LED2);		//  F411RE - LED2 green = PA_5
DigitalOut 		green(LED1);
DigitalOut 		dbg1(Y08);
DigitalOut 		dbg2(Y09);
InterruptIn 	button(USER_BUTTON);

USBSerial 		BusDbg;
//Serial 			pc(Y05, Y04);
//Serial 			pc2(X11, X09);

SerialProtocol Bus1(Y05, Y04, 115200);	// tx, rx - realny uart
SerialProtocol Bus2(X11, X09, 115200);	// tx, rx - realny uart



uint8_t 		pucTxt[50], pucData[500];
uint16_t 		i = 0;


//RtosTimer TmrStateMachine = RtosTimer(Nevim, osTimerPeriodic, (void *)0);


void Dbg1(uint8_t i){
	dbg1 = i;
}
void Tgl1(void){
	dbg1 = !dbg1;
}
void Dbg2(uint8_t i){
	dbg2 = i;
}
void Tgl2(void){
	dbg2 = !dbg2;
}


// CreateDummyData
void CreateDummyData(uint8_t* pucData, uint16_t uiLen) {
	for (uint16_t j = 0; j < uiLen; j++) {

		pucData[j] = (uint8_t) ('A') + j % 26;
	}
}


void ButtonFun(void){
	red = !red;
	wait_ms(250);

	//BusDbg.printf((const char*)"Button pressed.\n\r");
    CreateDummyData(pucData, 340);
    Bus2.SendData(pucData, 340);
}



int main() {


	green = 1; 	red = 1; Dbg1(1); Dbg2(1); 	wait(0.5);
	green = 0; 	red = 0; Dbg1(0); Dbg2(0); 	wait(3);
	button.rise(&ButtonFun);
	BusDbg.printf("YODA 2G - protokol test.\n\r");


    while(1) {
       	// strcpy(pucTxt, "Pokusny text.\n\r");
    	Bus1.xxx();
    	Bus2.xxx();

    	if((i % 5) == 0){
    		green = !green;
    	}


		//pc.printf("qqqqqqq\r\n");
		//pc2.printf("2222222\r\n");}

    	i++;
    	wait_ms(20);
    }
}



#ifdef fdfd

#include "mbed.h"
#include "USBSerial.h"

//Virtual serial port over USB
USBSerial serial;
DigitalOut red(LED1);		//  F411RE - LED2 green = PA_5
DigitalOut green(LED2);

int main(void) {
	red = 1;
	green = 1;

    while(1)    {
        serial.printf("I am a virtual serial port\r\n");
        green = !green;
        wait(0.5);
    }
}

#endif
