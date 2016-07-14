#include "main.h"
#include "ProtocolDefinitions.h"
#include "CommunicationInterface.h"


DigitalOut 		red(LED_RED);		//  F411RE - LED2 green = PA_5
DigitalOut 		green(LED_GREEN);
DigitalOut 		sys(LED_SYS);
InterruptIn 	button(USER_BUTTON);

uint8_t 		pucTxt[50], pucData[700];
uint16_t 		i = 0;

Serial 			BusDbg(SERIAL_TX, SERIAL_RX);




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


void ButtonFun(void){
	uint32_t uiLen = 650;
	red = !red;
	wait_ms(250);

	BusDbg.printf((const char*)"Button pressed.\n\r");
    CreateDummyData(pucData, uiLen);

   	//Wrls.SendData(pucData, uiLen);
    Bus1.SendData(pucData, uiLen, SHORT_ID_YODA);
    //Bus1.DeviceExchangeID();
    //Bus2.SendBin(0, uiLen);
	BusDbg.printf((const char*)"Button exit.\n\r");
}




int main() {
	green = 1; 	red = 1; sys = 1; wait(0.2);
	green = 0; 	red = 0; sys = 0; wait(0.2);

	button.rise(&ButtonFun);
	BusDbg.baud(115200);
	GetChipID((char *)pucTxt);
	BusDbg.printf("BUS kit G2 - protokol test - %s,\n\rChip ID: 0x%s(seed %d)\n\r", __TIME__, pucTxt, GetChipSeed());


	InitCommunication();


	BusDbg.printf("------------\n\r");
	for(int i = 0; i < 5; i++){
		BusDbg.printf("%d: %3dms\n\r", i, (rand() % (64 + 4*i)) << 3);
	}
	BusDbg.printf("------------\n\r\n\r");

    while(1) {
    	//BusDbg.printf("%d\n\r", rand());
       	Thread::wait(200);
    	sys = !sys;
    }
}



#ifdef fdfd

#include "mbed.h"
//#include "USBSerial.h"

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
