
#include "main.h"
#include "CommunicationInterface.h"

//USBSerial 		BusDbg;
//Serial 			pc(Y05, Y04);
//Serial 			pc2(X11, X09);

Serial BusDbg(RPI_TX,RPI_RX);
SerialProtocol Bus1(Y05, Y04, 115200);
SerialProtocol Bus2(X11, X09, 115200);



void UartBus1_CallbackRxFinished(void){
	BusDbg.printf((const char*)"***** Rx Finished Callback = %03dB.\n\r", Bus1.psItf->ulRxDataSize);
	for(uint16_t i = 0; i < Bus1.psItf->ulRxDataSize; i++){
		BusDbg.printf((const char*)"%c,", Bus1.psItf->pucRxData[i]);
	}
	BusDbg.printf((const char*)"%\n\r");
	Bus1.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
}

void UartBus1_CallbackTxFinished(void){
	BusDbg.printf((const char*)"***** Tx Finished Callback - ALL SEND.\n\r");
}

void UartBus1_CallbackRxLongData(void){
	BusDbg.printf((const char*)"***** Rx Long Data Detected Callback.\n\r");
}
void UartBus1_CallbackRxLongPart(void){
	BusDbg.printf((const char*)"***** Rx Long - data available Callback = %03dB.\n\r", Bus1.psItf->ulRxDataSize);
	for(uint16_t i = 0; i < Bus1.psItf->ulRxDataSize; i++){
		BusDbg.printf((const char*)"%c,", Bus1.psItf->pucRxData[i]);
	}
	BusDbg.printf((const char*)"%\n\r");
	Bus1.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
}

void UartBus1_CallbackOverFlow(void){
	BusDbg.printf((const char*)"***** OverFlow Callback.\n\r");
}



void InitCommunication(void){
	Bus1.CallbackRxFinished(&UartBus1_CallbackRxFinished);
	Bus1.CallbackTxFinished(&UartBus1_CallbackTxFinished);
	Bus1.CallbackRxLongData(&UartBus1_CallbackRxLongData);
	Bus1.CallbackRxLongPart(&UartBus1_CallbackRxLongPart);
	Bus1.CallbackOverFlow(&UartBus1_CallbackOverFlow);
}

