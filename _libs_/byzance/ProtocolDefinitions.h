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

#define		DATA_RX_SIZE_BUFF			(500)	// Velikost bufferu na cista (!) prichozi data. Sude cislo!
#define		PCKT_ACK_EVERY				(1)		// Po kolika datovych packetech se posle ACK
#define		PCKT_BUFF_DEPTH				(PCKT_ACK_EVERY)		// Pocet bufferu pro Rx data packetu

#define		BIN_BLOCK_CONST				(3*3)
#define		BIN_BLOCK_SIZE				((uint32_t)(BIN_BLOCK_CONST * PCKT_ACK_EVERY * PCKT_SIZE_DATA))	// Velikost bloku binarky, ktera se najednou nacte
																// MCU na wrlskit 2g STM32F030CC, tzn. page size = 2kB, 32kB RAM, 256kB FLASH

#define		TIMEOUT_RX_CLEAR_BUFF		(400)	// [ms] - cas k vymazani rx bufferu
#define		TIMEOUT_TX_REPEAT_DELAY		(500)	// [ms] - cas, po kterem jsou poprve zopakovana data (= cas na prijmuti ACK packetu)
#define		TIMEOUT_TX_REPEAT_PERIOD	(200)	// [ms] - cas mezi znovu vyslanim opakovanych dat
#define 	TIMEOUT_ATTEMPT_CNT			(18)		// Kolikrat se pokusim zopakovat zpravu nez se na to vykaslu (!!! min. 2 !!!)


#define		SHORT_ID_BASE_ADD			((int16_t)0x0000)
#define 	SHORT_ID_YODA				((int16_t)0x00F0)
//#define 	SHORT_ID_ACK				((int16_t)0x00F1)
#define 	SHORT_ID_DEV_DEF			((int16_t)0x00FF)


#if DATA_RX_SIZE_BUFF/2 < (PCKT_SIZE_DATA * PCKT_ACK_EVERY)
	#pragma message ( "Unsafe PCKT_ACK_EVERY count (too high value)." )
#endif

#if DATA_RX_SIZE_BUFF < (PCKT_SIZE_DATA * PCKT_ACK_EVERY)
	#error Value PCKT_ACK_EVERY too high (higher than DATA_RX_SIZE_BUFF)
#endif


#if TIMEOUT_ATTEMPT_CNT < 12
	#error Value TIMEOUT_ATTEMPT_CNT low. ClearRxPcktBuff may be called to often.
#endif





// Nastaveni debugovacich vypisu
#define 	PRTCLDBG_STATE_MACHINE		0	// Debug behu stavove masiny
#define 	PRTCLDBG					1	// Debug vypis na nizsi urovni protokolu
#define		PRTCLDBG_CB					1	// Debug vypis pro callbacky protocolu.
#define 	UPPERDBG					1	// Debug vypis vyssi vrstvy.
#define 	PCKTDBG						0	// Debug vypis pri vtvareni pcktu.
#define 	DEVLISTSDBG					1	// Debug vypis dev listu
#define		NEWPCKTDBG					0	// Debug pro veci okolo neveho pcktu
#define		SENDER_DBG					1
#define		PROT_PLUS_DBG				1


// Nastaveni debugovacich IO pinu
#define		IO_CLEAR_ENABLE				0
#define		IO_BYTE_ENABLE				0
#define		IO_BASE_PCKT_ENABLE			0



#if PRTCLDBG
	#define			BUSDBG(...);  		ByzanceLogger::debug(__VA_ARGS__);
#else
	#define			BUSDBG(...);		{}
#endif

#if PRTCLDBG_CB
	#define			BUSDBG_CB(...);  	ByzanceLogger::debug(__VA_ARGS__);
#else
	#define			BUSDBG_CB(...);		{}
#endif

#if UPPERDBG
	#define			BUSDBG_UPP(...);	ByzanceLogger::debug(__VA_ARGS__);
#else
	#define			BUSDBG_UPP(...);	{}
#endif


#if DEVLISTSDBG
	#define			BUSDBG_DL(...);		ByzanceLogger::debug(__VA_ARGS__);
#else
	#define			BUSDBG_DL(...);		{}
#endif

#if NEWPCKTDBG
	#define			BUSDBG_PCKT(...);	ByzanceLogger::debug(__VA_ARGS__);
#else
	#define			BUSDBG_PCKT(...);	{}
#endif




#if SENDER_DBG
	#define			SENDER(...);	ByzanceLogger::log(__VA_ARGS__);
#else
	#define			SENDER(...);	{}
#endif

#if PROT_PLUS_DBG
	#define			PROT_PLUS(...);	ByzanceLogger::log(__VA_ARGS__);
#else
	#define			PROT_PLUS(...);	{}
#endif





#if IO_CLEAR_ENABLE
    #define		IO_CLEAN(...)   		__VA_ARGS__
#else
	#define		IO_CLEAN(...)
#endif


#if IO_BYTE_ENABLE
    #define		IO_BYTE(...)   			__VA_ARGS__
#else
	#define		IO_BYTE(...)
#endif

#if IO_BASE_PCKT_ENABLE
    #define		IO_BASE_PCKT(...)   	__VA_ARGS__
#else
	#define		IO_BASE_PCKT(...)
#endif



enum DataTypes { TYPE_USER_DATA = 0, TYPE_BINARY, TYPE_EXCHANGE_ID, TYPE_ERROR_STATE};




#endif	// PROTOCOLDEFINITIONS_H_
