/*
 * CommunicationInterface.h
 *
 *  Created on: 28. 6. 2016
 *      Author: Viktor
 */

#ifndef COMMUNICATIONINTERFACE_H_
#define COMMUNICATIONINTERFACE_H_

#include "byzance.h"


#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)

	void BusRs485_CallbackRxFinished(void);
	void BusRs485_CallbackTxFinished(void);
	void BusRs485_CallbackRxLongData(void);
	void BusRs485_CallbackRxLongPart(void);
	void BusRs485_CallbackOverFlow(void);
	void BusRs485_CallbackTxFailed(void);

	void UartWrls_CallbackRxFinished(void);
	void UartWrls_CallbackTxFinished(void);
	void UartWrls_CallbackRxLongData(void);
	void UartWrls_CallbackRxLongPart(void);
	void UartWrls_CallbackOverFlow(void);
	void UartWrls_CallbackTxFailed(void);

#elif defined(TARGET_BYZANCE_BUSKITG2)
	//extern SerialProtocol Bus1;
	void BusRs485_CallbackRxFinished(void);
	void BusRs485_CallbackTxFinished(void);
	void BusRs485_CallbackRxLongData(void);
	void BusRs485_CallbackRxLongPart(void);
	void BusRs485_CallbackOverFlow(void);
	void BusRs485_CallbackTxFailed(void);

#elif defined(TARGET_BYZANCE_WRLSKITG2)
	//extern WirelessProtocol	Wrls;

	void UartWrls_CallbackRxFinished(void);
	void UartWrls_CallbackTxFinished(void);
	void UartWrls_CallbackRxLongData(void);
	void UartWrls_CallbackRxLongPart(void);
	void UartWrls_CallbackOverFlow(void);
	void UartWrls_CallbackTxFailed(void);
#else
	#error "Unknown target."
#endif




//void InitCommunication(void);
//void CommunicationStateMachine(void const *args);
//void CommunicationStateMachine(void);

/*

typedef struct BinUpdStruct{
    uint8_t        pucRxData;
    uint32_t    ulRxDataSize;    // Aktualni delka dat
    uint8_t        ucRxFlag;        // Aplikace nastavuje sama do 1, uzivatel po vyzvednuti dat nastavi 0.
}BinUpdTypeDef;



*/



#endif /* COMMUNICATIONINTERFACE_H_ */
