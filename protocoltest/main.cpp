#include "main.h"
#include "ProtocolDefinitions.h"
#include "CommunicationInterface.h"
#include "extmem.h"
#include "extmem_config.h"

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
    //Bus1.SendData(pucData, uiLen, SHORT_ID_BROADCAST);
    Bus1.SendBin(2400, SHORT_ID_BROADCAST);

    //Bus2.SendBin(0, uiLen);pcID


    //sDevList.print_dev_list();
    BusDbg.printf((const char*)"Button exit.\n\r");
}





int main() {
	static uint8_t i =0;

	green = 1; 	red = 1; sys = 1; /*Dbg1(1); Dbg2(1); */	wait(0.2);
	green = 0; 	red = 0; sys = 0; /*Dbg1(0); Dbg2(0);*/ 	wait(0.2);
	button.rise(&ButtonFunCall);
	BusDbg.baud(115200);
	GetChipID((char *)pucTxt);
	BusDbg.printf((const char*)"YODA 2G  - protokol test - %s,\n\rChip ID: 0x%s (%d)\n\r", __TIME__, pucTxt, GetChipSeed());


	/*
	ExtMem 				*_extmem;
	external_spiflash 	spi_settings;
	uint8_t 			pcPole[2500], temp[500];


	spi_settings.speed	 		= 84000000;
	spi_settings.manID	 		= 0x20;
	spi_settings.memType		= 0xBA;
	spi_settings.memCap 		= 0x17;
	spi_settings.size 			= SPIFLASH_SIZE;
	spi_settings.sectors 		= SPIFLASH_SECTORS;
	spi_settings.sector_size 	= SPIFLASH_SECTOR_SIZE;
	spi_settings.subsectors 	= SPIFLASH_SUBSECTORS;
	spi_settings.subsector_size = SPIFLASH_SUBSECTOR_SIZE;
	spi_settings.pages 			= SPIFLASH_PAGES;
	spi_settings.page_size 		= SPIFLASH_PAGE_SIZE;
	spi_settings.otp_bytes 		= SPIFLASH_OTP_BYTES;
	//PC_3, PC_2, PB_10, PD_7
	spi_settings.spi_mosi		= PC_3;
	spi_settings.spi_miso		= PC_2;
	spi_settings.spi_sck		= PB_10;
	spi_settings.spi_csn		= PD_7;

	_extmem = new ExtMem(spi_settings);
	BUSDBG("ExtFlash inited.\n\r");

	CreateDummyData(pcPole, 2500);



	_extmem->write_data(EXTPART_DEVICE_FIRMWARE,0, pcPole, 2500);
	wait_ms(250);
	BUSDBG("Dummy wrote.\n\r");

	// Nactu prvni blok
	_extmem->read_data(EXTPART_DEVICE_FIRMWARE, 0, temp, 2500);


	for(uint32_t i; i < 4*BIN_BLOCK_SIZE; i++){
		BusDbg.printf("%c,", temp[i]);
	}
	BusDbg.printf("\n\r");
*/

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
