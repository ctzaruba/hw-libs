/*
 * CommunicationInterface.h
 *
 *  Created on: 28. 6. 2016
 *      Author: Viktor
 */

#ifndef COMMUNICATIONINTERFACE_H_
#define COMMUNICATIONINTERFACE_H_

#include "main.h"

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

void InitCommunication(void);

#endif /* COMMUNICATIONINTERFACE_H_ */
