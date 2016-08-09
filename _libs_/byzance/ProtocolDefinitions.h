/*
 * ProtocolDefinitions.h
 *
 *  Created on: 30. 6. 2016
 *      Author: Viktor
 */


#ifndef PROTOCOLDEFINITIONS_H_
#define PROTOCOLDEFINITIONS_H_

#include "ByzanceLogger.h"

//#define 	PRTCLDBG_STATE_MACHINE
#define 	PRTCLDBG		// Debug vypis na nizsi urovni protokolu
#define		PRTCLDBG_CB		// Debug vypis pro callbacky protocolu.
#define 	UPPERDBG		// Debug vypis vyssi vrstvy.
#define 	PCKTDBG			// Debug vypis pri vtvareni pcktu.
#define 	DEVLISTSDBG		// Debug vypis dev listu


#ifdef PRTCLDBG
	#define			BUSDBG(...);  ByzanceLogger::debug(__VA_ARGS__);
#else
	#define			BUSDBG(...);	{}
#endif

#ifdef PRTCLDBG_CB
	#define			BUSDBG_CB(...);  ByzanceLogger::debug(__VA_ARGS__);
#else
	#define			BUSDBG_CB(...);	{}
#endif

#ifdef UPPERDBG
	#define			BUSDBG_UPP(...);	ByzanceLogger::debug(__VA_ARGS__);
#else
	#define			BUSDBG_UPP(...);	{}
#endif


#ifdef DEVLISTSDBG
	#define			BUSDBG_DL(...);	ByzanceLogger::debug(__VA_ARGS__);
#else
	#define			BUSDBG_DL(...);	{}
#endif


#define	SHORT_ID_BASE_ADD			((int16_t)0x0000)
#define SHORT_ID_YODA				((int16_t)0x00F0)
#define SHORT_ID_ACK				((int16_t)0x00F1)
#define SHORT_ID_DEV_DEF			((int16_t)0x00FF)

enum DataTypes { TYPE_USER_DATA = 0, TYPE_BINARY, TYPE_EXCHANGE_ID, TYPE_ERROR_STATE};


#endif	// PROTOCOLDEFINITIONS_H_
