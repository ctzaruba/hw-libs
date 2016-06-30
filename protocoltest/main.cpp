#include "main.h"




DigitalOut 		red(LED2);		//  F411RE - LED2 green = PA_5
DigitalOut 		green(LED1);
DigitalOut 		sys(LED_SYS);
DigitalOut 		dbg1(Y08);
DigitalOut 		dbg2(Y09);
InterruptIn 	button(USER_BUTTON);

uint8_t 		pucTxt[50], pucData[700];
uint16_t 		i = 0;


Serial 				BusDbg(RPI_TX,RPI_RX);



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



/* Vygeneruje testovaci data
*
* @param pucData
* @param ucLength - pocet dat v bytech
*/
void CreateDummyData(uint8_t* pucData, uint16_t uiLen) {
	for (uint16_t j = 0; j < uiLen; j++) {
		pucData[j] = (uint8_t) ('A') + j % 26;
	}
}


void ButtonFun(void){
	uint32_t uiLen = 650;
	red = !red;
	wait_ms(250);

	BusDbg.printf((const char*)"Button pressed.\n\r");
    CreateDummyData(pucData, uiLen);

   	//Wrls.SendData(pucData, uiLen);
    //Bus2.SendData(pucData, uiLen);
    Bus2.SendBin(0, uiLen);
}




int main() {

	green = 1; 	red = 1; sys = 1; /*Dbg1(1); Dbg2(1); */	wait(0.2);
	green = 0; 	red = 0; sys = 0; /*Dbg1(0); Dbg2(0);*/ 	wait(0.2);
	button.rise(&ButtonFun);
	BusDbg.baud(115200);
	BusDbg.printf("YODA 2G - protokol test.\n\r");

	InitCommunication();


    while(1) {
    	Thread::wait(200);
    	sys = !sys;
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
