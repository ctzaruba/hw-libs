
#include "main.h"
#include "CommunicationInterface.h"
#include "extmem.h"


//USBSerial 		BusDbg;
//Serial 			pc(Y05, Y04);
//Serial 			pc2(X11, X09);

Thread 				*CommThread;
external_spiflash 	spi_settings;
ExtMem 				*extmem;

Serial 				BusDbg(RPI_TX,RPI_RX);
SerialProtocol 		Bus1(Y05, Y04, 115200);
SerialProtocol 		Bus2(X11, X09, 115200);
WirelessProtocol	Wrls(Y17, Y14, Y16, Y15, Y11, Y19, Y08, Y10, Y12, Y18);	// YODA




void InitExtFlash(void){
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

	extmem = new ExtMem(spi_settings);
}



void InitCommunication(void){
	Bus1.CallbackRxFinished(&UartBus1_CallbackRxFinished);
	Bus1.CallbackTxFinished(&UartBus1_CallbackTxFinished);
	Bus1.CallbackRxLongData(&UartBus1_CallbackRxLongData);
	Bus1.CallbackRxLongPart(&UartBus1_CallbackRxLongPart);
	Bus1.CallbackOverFlow(&UartBus1_CallbackOverFlow);

	Bus2.CallbackRxFinished(&UartBus2_CallbackRxFinished);
	Bus2.CallbackTxFinished(&UartBus2_CallbackTxFinished);
	Bus2.CallbackRxLongData(&UartBus2_CallbackRxLongData);
	Bus2.CallbackRxLongPart(&UartBus2_CallbackRxLongPart);
	Bus2.CallbackOverFlow(&UartBus2_CallbackOverFlow);


	Wrls.CallbackRxFinished(&UartWrls_CallbackRxFinished);
	Wrls.CallbackTxFinished(&UartWrls_CallbackTxFinished);
	Wrls.CallbackRxLongData(&UartWrls_CallbackRxLongData);
	Wrls.CallbackRxLongPart(&UartWrls_CallbackRxLongPart);
	Wrls.CallbackOverFlow(&UartWrls_CallbackOverFlow);

	CommThread = new Thread(CommunicationStateMachine);
	CommThread->set_priority(osPriorityAboveNormal);
}




void UartBus1_CallbackRxFinished(void){
	BusDbg.printf((const char*)"***** BUS1 Rx Finished Callback = %03dB.\n\r", Bus1.psItf->ulRxDataSize);
	for(uint16_t i = 0; i < Bus1.psItf->ulRxDataSize; i++){
		BusDbg.printf((const char*)"%c,", Bus1.psItf->pucRxData[i]);
	}
	BusDbg.printf((const char*)"%\n\r");
	Bus1.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
}

void UartBus1_CallbackTxFinished(void){
	BusDbg.printf((const char*)"***** BUS1 Tx Finished Callback - ALL SEND.\n\r");
}

void UartBus1_CallbackRxLongData(void){
	BusDbg.printf((const char*)"***** BUS1 Rx Long Data Detected Callback.\n\r");
}
void UartBus1_CallbackRxLongPart(void){
	BusDbg.printf((const char*)"***** BUS1 Rx Long - data available Callback = %03dB.\n\r", Bus1.psItf->ulRxDataSize);
	for(uint16_t i = 0; i < Bus1.psItf->ulRxDataSize; i++){
		BusDbg.printf((const char*)"%c,", Bus1.psItf->pucRxData[i]);
	}
	BusDbg.printf((const char*)"%\n\r");
	Bus1.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
}

void UartBus1_CallbackOverFlow(void){
	BusDbg.printf((const char*)"***** BUS1 OverFlow Callback.\n\r");
}






void UartBus2_CallbackRxFinished(void){
	BusDbg.printf((const char*)"***** BUS2 Rx Finished Callback = %03dB.\n\r", Bus2.psItf->ulRxDataSize);
	for(uint16_t i = 0; i < Bus2.psItf->ulRxDataSize; i++){
		BusDbg.printf((const char*)"%c,", Bus2.psItf->pucRxData[i]);
	}
	BusDbg.printf((const char*)"%\n\r");
	Bus2.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
}

void UartBus2_CallbackTxFinished(void){
	BusDbg.printf((const char*)"***** BUS2 Tx Finished Callback - ALL SEND.\n\r");
}

void UartBus2_CallbackRxLongData(void){
	BusDbg.printf((const char*)"***** BUS2 Rx Long Data Detected Callback.\n\r");
}
void UartBus2_CallbackRxLongPart(void){
	BusDbg.printf((const char*)"***** BUS2 Rx Long - data available Callback = %03dB.\n\r", Bus2.psItf->ulRxDataSize);
	for(uint16_t i = 0; i < Bus2.psItf->ulRxDataSize; i++){
		BusDbg.printf((const char*)"%c,", Bus2.psItf->pucRxData[i]);
	}
	BusDbg.printf((const char*)"%\n\r");
	Bus2.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
}

void UartBus2_CallbackOverFlow(void){
	BusDbg.printf((const char*)"***** BUS2 OverFlow Callback.\n\r");
}






void UartWrls_CallbackRxFinished(void){
	BusDbg.printf((const char*)"***** WRLS Rx Finished Callback = %03dB.\n\r", Wrls.psItf->ulRxDataSize);
	for(uint16_t i = 0; i < Wrls.psItf->ulRxDataSize; i++){
		BusDbg.printf((const char*)"%c,", Wrls.psItf->pucRxData[i]);
	}
	BusDbg.printf((const char*)"%\n\r");
	Wrls.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
}

void UartWrls_CallbackTxFinished(void){
	BusDbg.printf((const char*)"***** WRLS Tx Finished Callback - ALL SEND.\n\r");
}

void UartWrls_CallbackRxLongData(void){
	BusDbg.printf((const char*)"***** WRLS Rx Long Data Detected Callback.\n\r");
}
void UartWrls_CallbackRxLongPart(void){
	BusDbg.printf((const char*)"***** WRLS Rx Long - data available Callback = %03dB.\n\r", Wrls.psItf->ulRxDataSize);
	for(uint16_t i = 0; i < Wrls.psItf->ulRxDataSize; i++){
		BusDbg.printf((const char*)"%c,", Wrls.psItf->pucRxData[i]);
	}
	BusDbg.printf((const char*)"%\n\r");
	Wrls.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
}

void UartWrls_CallbackOverFlow(void){
	BusDbg.printf((const char*)"***** WRLS OverFlow Callback.\n\r");
}




void CommunicationStateMachine(void const *args){
	while(true){
		//Bus1.StateMachine();
		Bus2.StateMachine();
		//Wrls.StateMachine();
		Thread::wait(50);
	}
}




