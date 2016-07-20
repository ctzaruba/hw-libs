/*
 * ProtocolDefinitions.h
 *
 *  Created on: 30. 6. 2016
 *      Author: Viktor
 */


#ifndef PROTOCOLDEFINITIONS_H_
#define PROTOCOLDEFINITIONS_H_

//#define PRTCLDBG_STATE_MACHINE
//#define PRTCLDBG		// Povoleni debug. vypisu na nizsi urovni protokolu - zakomentovano, nepada
//#define UPPERDBG		// Debug vypis vyssi vrstvy
//#define PCKTDBG		// Debug vypis pri vtvareni pcktu
//#define DEVLISTSDBG
//#define PRTCLDBG_XX
//#define PRTCLDBG_YY
//#define PRTCLDBG_AA
//#define PRTCLDBG_DD


//YODA on prtcdbg,  PRTCLDBG_XX on, dev PRTCLDBG on,  PRTCLDBG_XX off - jede
//YODA on prtcdbg,  PRTCLDBG_XX on, dev PRTCLDBG off, PRTCLDBG_XX on - NEjede
//YODA off prtcdbg, PRTCLDBG_XX on, dev PRTCLDBG on,  PRTCLDBG_XX on - NEjede
//YODA on prtcdbg, PRTCLDBG_XX off, dev PRTCLDBG on,  PRTCLDBG_XX on - jede

//PRTCLDBG_YY


// bez dubug vypisu v CreateDataPckt to spadne v device

// PCKTDBG DEV - povoleny vypisi,yoda zakaz:  zasek
// PCKTDBG DEV- povoleny vypisi,yoda povoleny:  ok

#ifdef PRTCLDBG
	#define			BUSDBG(...);	{BusDbg.printf(__VA_ARGS__);}
#else
	#define			BUSDBG(...);	{}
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


#define	SHORT_ID_BASE_ADD			((uint16_t)0x0100)
#define SHORT_ID_YODA				((uint16_t)0x00FF)
#define SHORT_ID_ACK				((uint16_t)0x0001)
#define SHORT_ID_BROADCAST			((uint16_t)0x0000)

enum DataTypes { TYPE_USER_DATA = 1, TYPE_BINARY, TYPE_EXCHANGE_ID, TYPE_ERROR_STATE = 255};







#endif	// PROTOCOLDEFINITIONS_H_
