/*
 * CommunicationInterface.h
 *
 *  Created on: 28. 6. 2016
 *      Author: Viktor
 */

#ifndef COMMUNICATIONINTERFACE_H_
#define COMMUNICATIONINTERFACE_H_

#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
	#include "SerialPckt.h"
	#include "SerialProtocol.h"
	#include "WirelessPckt.h"
	#include "WirelessProtocol.h"
	#include "Protocol.h"
	#include "extmem.h"
#elif defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
	#include "SerialPckt.h"
	#include "SerialProtocol.h"
	#include "Protocol.h"
#elif defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER)
	#include "WirelessPckt.h"
	#include "WirelessProtocol.h"
	#include "Protocol.h"
#else
	#error "Unknown target."
#endif



#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
	extern SerialProtocol Bus1;
	extern SerialProtocol Bus2;
	extern WirelessProtocol	Wrls;
	extern DeviceList sDevList;

	void UartBus1_CallbackRxFinished(void);
	void UartBus1_CallbackTxFinished(void);
	void UartBus1_CallbackRxLongData(void);
	void UartBus1_CallbackRxLongPart(void);
	void UartBus1_CallbackOverFlow(void);
	void UartBus1_CallbackTxFailed(void);


	void UartBus2_CallbackRxFinished(void);
	void UartBus2_CallbackTxFinished(void);
	void UartBus2_CallbackRxLongData(void);
	void UartBus2_CallbackRxLongPart(void);
	void UartBus2_CallbackOverFlow(void);
	void UartBus2_CallbackTxFailed(void);

	void UartWrls_CallbackRxFinished(void);
	void UartWrls_CallbackTxFinished(void);
	void UartWrls_CallbackRxLongData(void);
	void UartWrls_CallbackRxLongPart(void);
	void UartWrls_CallbackOverFlow(void);
	void UartWrls_CallbackTxFailed(void);

#elif defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
	extern SerialProtocol Bus1;
	void UartBus1_CallbackRxFinished(void);
	void UartBus1_CallbackTxFinished(void);
	void UartBus1_CallbackRxLongData(void);
	void UartBus1_CallbackRxLongPart(void);
	void UartBus1_CallbackOverFlow(void);
	void UartBus1_CallbackTxFailed(void);

#elif defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER)
	extern WirelessProtocol	Wrls;

	void UartWrls_CallbackRxFinished(void);
	void UartWrls_CallbackTxFinished(void);
	void UartWrls_CallbackRxLongData(void);
	void UartWrls_CallbackRxLongPart(void);
	void UartWrls_CallbackOverFlow(void);
	void UartWrls_CallbackTxFailed(void);
#else
	#error "Unknown target."
#endif




void InitCommunication(void);
void CommunicationStateMachine(void const *args);
//void CommunicationStateMachine(void);



typedef struct BinUpdStruct{
    uint8_t        pucRxData;
    uint32_t    ulRxDataSize;    // Aktualni delka dat
    uint8_t        ucRxFlag;        // Aplikace nastavuje sama do 1, uzivatel po vyzvednuti dat nastavi 0.
}BinUpdTypeDef;







#endif /* COMMUNICATIONINTERFACE_H_ */
