/*
 * main.h
 *
 *  Created on: 24. 6. 2016
 *      Author: Viktor
 */

#ifndef MAIN_H_
#define MAIN_H_

#define SDBG
#define SDBG_STATE_MACHINE

#include <stdlib.h>
#include "string.h"

#include "mbed.h"
#include "rtos.h"
#include <Timer.h>
#include "Serial.h"
#include "USBSerial.h"

#if 0
#include "byzance.h"
#endif
#include "nrf905_mbed.h"
#include "extmem.h"

#include "ProtocolTimeout.h"
#include "CommunicationInterface.h"
#include "SerialPckt.h"
#include "WirelessPckt.h"
#include "Protocol.h"
#include "SerialProtocol.h"
#include "WirelessProtocol.h"








extern void 		Dbg1(uint8_t i);
extern void 		Tgl1(void);
extern void 		Tgl2(void);
extern void 		Dbg2(uint8_t i);


#endif /* MAIN_H_ */
