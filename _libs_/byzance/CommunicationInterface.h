/*
 * CommunicationInterface.h
 *
 *  Created on: 28. 6. 2016
 *      Author: Viktor
 */

#ifndef COMMUNICATIONINTERFACE_H_
#define COMMUNICATIONINTERFACE_H_

#include "ProtocolTimeout.h"
#include "CommunicationInterface.h"
#include "SerialPckt.h"
#include "WirelessPckt.h"
#include "Protocol.h"
#include "SerialProtocol.h"
#include "WirelessProtocol.h"

#include "SerialPckt.h"
#include "Protocol.h"
#include "SerialProtocol.h"
#include "WirelessProtocol.h"

extern Serial BusDbg;
extern SerialProtocol Bus1;
extern SerialProtocol Bus2;
extern WirelessProtocol	Wrls;


void UartBus1_CallbackRxFinished(void);
void UartBus1_CallbackTxFinished(void);
void UartBus1_CallbackRxLongData(void);
void UartBus1_CallbackRxLongPart(void);
void UartBus1_CallbackOverFlow(void);

void UartBus2_CallbackRxFinished(void);
void UartBus2_CallbackTxFinished(void);
void UartBus2_CallbackRxLongData(void);
void UartBus2_CallbackRxLongPart(void);
void UartBus2_CallbackOverFlow(void);

void UartWrls_CallbackRxFinished(void);
void UartWrls_CallbackTxFinished(void);
void UartWrls_CallbackRxLongData(void);
void UartWrls_CallbackRxLongPart(void);
void UartWrls_CallbackOverFlow(void);

void InitCommunication(void);
void CommunicationStateMachine(void const *args);

#endif /* COMMUNICATIONINTERFACE_H_ */
