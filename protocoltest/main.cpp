#include "main.h"
#include "ProtocolDefinitions.h"
#include "CommunicationInterface.h"
#include "extmem.h"
#include "extmem_config.h"

#include "support_functions.h"

extern DeviceList sDevList;


DigitalOut 		red(LED2);		//  F411RE - LED2 green = PA_5
DigitalOut 		green(LED1);
DigitalOut 		sys(LED_SYS);
InterruptIn 	button(USER_BUTTON);

uint8_t 		pucTxt[50], pucData[700];
uint16_t 		i = 0;
volatile uint8_t		ucButtCall = 0;

Serial 			BusDbg(RPI_TX,RPI_RX);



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

void ButtonFunCall(void){
	ucButtCall = 1;
}


void ButtonFun(void){
	uint32_t uiLen = 200;
	red = !red;
	wait_ms(250);

	BusDbg.printf((const char*)"Button pressed.\n\r");
    CreateDummyData(pucData, uiLen);

   	//Wrls.SendData(pucData, uiLen);
    //Bus1.SendData(pucData, uiLen, SHORT_ID_BASE_ADD + 2);
    Bus1.SendBin(2400, SHORT_ID_BASE_ADD + 2);

    //Bus2.SendBin(0, uiLen);pcID


    sDevList.print_dev_list();
    BusDbg.printf((const char*)"Button exit.\n\r");
}





int main() {
	static uint8_t i =0;

	green = 1; 	red = 1; sys = 1; /*Dbg1(1); Dbg2(1); */	wait(0.2);
	green = 0; 	red = 0; sys = 0; /*Dbg1(0); Dbg2(0);*/ 	wait(0.2);
	button.rise(&ButtonFunCall);
	BusDbg.baud(115200);
	get_full_id((char *)pucTxt);
	BusDbg.printf((const char*)"YODA 2G  - protokol test - %s,\n\rChip ID: 0x%s (%d)\n\r", __TIME__, pucTxt, get_chip_seed());

	InitCommunication();

	while(1) {
       	Thread::wait(200);
       	sys = !sys;
       	if(ucButtCall == 1){
       		ucButtCall = 0;
       		ButtonFun();
       	}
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
