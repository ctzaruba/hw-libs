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
//#define 	PRTCLDBG		// Debug vypis na nizsi urovni protokolu
#define		PRTCLDBG_CB		// Debug vypis pro callbacky protocolu.
#define 	UPPERDBG		// Debug vypis vyssi vrstvy.
//#define 	PCKTDBG			// Debug vypis pri vtvareni pcktu.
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





#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
	#define STM32_UUID ((uint32_t *)0x1FFF7A10)		// STM32F4 - RM0090.pdf
#elif defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
	#define STM32_UUID ((uint32_t *)0x1FFFF7AC)		// STM32F0 - RM0091.pdf
#elif defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER)
	#define STM32_UUID ((uint32_t *)0x1FFFF7AC)		// STM32F0 - RM0091.pdf
#else
	#error "Unknown target."
#endif


#define	SHORT_ID_BASE_ADD			((uint16_t)0x0000)
#define SHORT_ID_YODA				((uint16_t)0xFFFF)
#define SHORT_ID_ACK				((uint16_t)0xFF01)
#define SHORT_ID_BROADCAST			((uint16_t)0xFF00)

enum DataTypes { TYPE_USER_DATA = 1, TYPE_BINARY, TYPE_EXCHANGE_ID, TYPE_ERROR_STATE = 255};







#endif	// PROTOCOLDEFINITIONS_H_
