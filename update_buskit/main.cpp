#include "main.h"
#include "ProtocolDefinitions.h"
#include "CommunicationInterface.h"

#include "support_functions.h"


DigitalOut 		red(LED_RED);		//  F411RE - LED2 green = PA_5
DigitalOut 		ledGreen(LED_GREEN);
DigitalOut 		sys(LED_SYS);
InterruptIn 	button(USER_BUTTON);

uint8_t 		pucTxt[50], pucData[700];
uint16_t 		i = 0;
volatile uint8_t		ucButtCall = 0;

Serial 			BusDbg(SERIAL_TX, SERIAL_RX);




extern "C" void HardFault_Handler() {
	BusDbg.printf(">>>>>>>>>>>>>>>>>>>>>>>> Hard Fault!\n");

	while(1){
		sys = !sys;
		wait_ms(40);
	}
    //NVIC_SystemReset();
}
extern "C" void NMI_Handler() {
	BusDbg.printf(">>>>>>>>>>>>>>>>>>>>>>>> NMI Fault!\n");
    //NVIC_SystemReset();
}
extern "C" void MemManage_Handler() {
	BusDbg.printf(">>>>>>>>>>>>>>>>>>>>>>>> MemManage Fault!\n");
    //NVIC_SystemReset();
}
extern "C" void BusFault_Handler() {
	BusDbg.printf(">>>>>>>>>>>>>>>>>>>>>>>> BusFault Fault!\n");
    //NVIC_SystemReset();
}
extern "C" void UsageFault_Handler() {
	BusDbg.printf(">>>>>>>>>>>>>>>>>>>>>>>> UsageFault Fault!\n");
    //NVIC_SystemReset();
}







/* Vygeneruje testovaci data
* @param pucData
* @param ucLength - pocet dat v bytech
*/
void CreateDummyData(uint8_t* pucData, uint16_t uiLen) {
	for (uint16_t j = 0; j < uiLen; j++) {
		pucData[j] = (uint8_t) ('A') + j % 26;
	}
}

/*
Chip ID: 0x001C00054247430D20363439(1654224715), 163ms <LF><CR>
Chip ID: 0x001300244247430E20363439(1653634923)<LF><CR>, 26ms
Chip ID: 0x001C00064247430D20363439(1654224716)<LF><CR>, 473ms
Cekal jsem 484ms a odeslal svoje full ID (001C00064247430D20363439)<LF><CR>
Cekal jsem 484ms a odeslal svoje full ID (001300244247430E20363439)<LF><CR>
Cekal jsem 484ms a odeslal svoje full ID (001C00054247430D20363439)<LF><CR>
*/

void ButtonFunCall(void){
	ucButtCall = 1;
}


void ButtonFun(void){
	uint32_t uiLen = 620;
	red = !red;
	wait_ms(250);

	BusDbg.printf((const char*)"Button pressed.\n\r");
    CreateDummyData(pucData, uiLen);

   	//Wrls.SendData(pucData, uiLen);
    Bus1.SendData(pucData, uiLen, SHORT_ID_YODA);
    //Bus2.SendBin(0, uiLen);pcID

    //sDevList.print_dev_list();
    BusDbg.printf((const char*)"Button exit.\n\r");
}



int main() {
	static uint8_t i =0;

	ledGreen = 1; 	red = 1; sys = 1; wait(0.2);
	ledGreen = 0; 	red = 0; sys = 0; wait(0.2);

	button.rise(&ButtonFun);
	BusDbg.baud(115200);
	get_full_id((char *)pucTxt);
	BusDbg.printf("BUS kit G2 - protokol test - %s,\n\rChip ID: 0x%s(seed %d)\n\r", __TIME__, pucTxt, get_chip_seed());


	BusDbg.printf("------------\n\r");
	for(int i = 0; i < 5; i++){
		BusDbg.printf("%d: %3dms\n\r", i, (rand() % (64 + 4*i)) << 3);
	}
	BusDbg.printf("------------\n\r\n\r");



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
//#include "USBSerial.h"

//Virtual serial port over USB
USBSerial serial;
DigitalOut red(LED1);		//  F411RE - LED2 green = PA_5
DigitalOut ledGreen(LED2);

int main(void) {
	red = 1;
	ledGreen = 1;

    while(1)    {
        serial.printf("I am a virtual serial port\r\n");
        ledGreen = !ledGreen;
        wait(0.5);
    }
}

#endif
