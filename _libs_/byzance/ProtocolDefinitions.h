/*
 * ProtocolDefinitions.h
 *
 *  Created on: 30. 6. 2016
 *      Author: Viktor
 */


#ifndef PROTOCOLDEFINITIONS_H_
#define PROTOCOLDEFINITIONS_H_

#include "ByzanceLogger.h"



#define 	PCKT_SIZE_ALL				(32)	// Fyzicka delka packetu na sbernici (v bytech)
#define		PCKT_SIZE_DATA				(24)	// Pocet datovych bytu v packetu.
#define		PCKT_ACK_LENGTH				(8)		// Celkova delka datove casti ACK packetu.

#define		DATA_RX_SIZE_BUFF			(300)	// Velikost bufferu na cista (!) prichozi data. Sude cislo!
#define		PCKT_ACK_EVERY				(1)		// Po kolika datovych packetech se posle ACK
#define		PCKT_BUFF_DEPTH				(PCKT_ACK_EVERY)		// Pocet bufferu pro Rx data packetu

#define		BIN_BLOCK_CONST				(3*3)
#define		BIN_BLOCK_SIZE				((uint32_t)(BIN_BLOCK_CONST * PCKT_ACK_EVERY * PCKT_SIZE_DATA))	// Velikost bloku binarky, ktera se najednou nacte
																// MCU na wrlskit 2g STM32F030CC, tzn. page size = 2kB, 32kB RAM, 256kB FLASH

#define		TIMEOUT_RX_CLEAR_BUFF		(800)	// [ms] - cas k vymazani rx bufferu
#define		TIMEOUT_TX_REPEAT_DELAY		(1000)	// [ms] - cas, po kterem jsou poprve zopakovana data (= cas na prijmuti ACK packetu)
#define		TIMEOUT_TX_REPEAT_PERIOD	(400)	// [ms] - cas mezi znovu vyslanim opakovanych dat
#define 	TIMEOUT_ATTEMPT_CNT			(6)	// Kolikrat se pokusim zopakovat zpravu nez se na to vykaslu (!!! min. 2 !!!)

#if DATA_RX_SIZE_BUFF/2 < (PCKT_SIZE_DATA * PCKT_ACK_EVERY)
	#pragma message ( "Unsafe PCKT_ACK_EVERY count (too high value)." )
#endif

#if DATA_RX_SIZE_BUFF < (PCKT_SIZE_DATA * PCKT_ACK_EVERY)
	#error Value PCKT_ACK_EVERY too high (higher than DATA_RX_SIZE_BUFF)
#endif







//#define 	PRTCLDBG_STATE_MACHINE
//#define 	PRTCLDBG		// Debug vypis na nizsi urovni protokolu
//#define		PRTCLDBG_CB		// Debug vypis pro callbacky protocolu.
#define 	UPPERDBG		// Debug vypis vyssi vrstvy.
#define 	PCKTDBG			// Debug vypis pri vtvareni pcktu.
#define 	DEVLISTSDBG		// Debug vypis dev listu
//#define		NEWPCKTDBG		// Debug pro veci okolo neveho pcktu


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

#ifdef NEWPCKTDBG
	#define			BUSDBG_PCKT(...);	ByzanceLogger::debug(__VA_ARGS__);
#else
	#define			BUSDBG_PCKT(...);	{}
#endif



#define	SHORT_ID_BASE_ADD			((int16_t)0x0000)
#define SHORT_ID_YODA				((int16_t)0x00F0)
#define SHORT_ID_ACK				((int16_t)0x00F1)
#define SHORT_ID_DEV_DEF			((int16_t)0x00FF)

enum DataTypes { TYPE_USER_DATA = 0, TYPE_BINARY, TYPE_EXCHANGE_ID, TYPE_ERROR_STATE};


#endif	// PROTOCOLDEFINITIONS_H_
