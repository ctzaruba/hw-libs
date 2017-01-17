/*
 * ProtocolDefinitions.h
 *
 *  Created on: 30. 6. 2016
 *      Author: Viktor
 */


#ifndef PROTOCOLDEFINITIONS_H_
#define PROTOCOLDEFINITIONS_H_


#include "ByzanceLogger.h"
#include "Serial.h"



#define		PROT_BASE_RX_MAX_LENGTH			(550)	// Velikost bufferu na cista (!) prichozi data. Sude cislo!
//#define		PCKT_ACK_EVERY				(1)		// Po kolika datovych packetech se posle ACK
#define		PCKT_BUFF_DEPTH					(PCKT_ACK_EVERY)		// Pocet bufferu pro Rx data packetu

//#define		BIN_BLOCK_CONST				(3*3)
//#define		BIN_BLOCK_SIZE				((uint32_t)(BIN_BLOCK_CONST * PCKT_ACK_EVERY * PCKT_SIZE_DATA))	// Velikost bloku binarky, ktera se najednou nacte


															// MCU na wrlskit 2g STM32F030CC, tzn. page size = 2kB, 32kB RAM, 256kB FLASH

#define		TIMEOUT_RX_CLEAR_BUFF		(60)	// [ms] - cas k vymazani rx bufferu
#define		TIMEOUT_TX_REPEAT_DELAY		(80)	// [ms] - cas, po kterem jsou poprve zopakovana data (= cas na prijmuti ACK packetu), musi byt delsi nez na mazani bufferu
#define		TIMEOUT_TX_REPEAT_PERIOD	(50)	// [ms] - cas mezi znovu vyslanim opakovanych dat
#define 	TIMEOUT_ATTEMPT_CNT			(10)	// Kolikrat se pokusim zopakovat zpravu nez se na to vykaslu (!!! min. 2 !!!)

//#if defined(TARGET_BYZANCE_YODAG2)
	#define	TIMEOUT_BUS_IDLE			(15)	// [ms] - doba, po kterou musi byt na sbernici klid, aby mohl zacit dalsi prenos.
	#define	TIMEOUT_BUS_IDLE_SHORT		(TIMEOUT_BUS_IDLE - 5)
/*#else
	#define	TIMEOUT_BUS_IDLE			(15)	// Pro device kratsi, aby stihli odpovidat
#endif*/


#define 	EXCHANGE_ID_FORCE_CNT		(3)		// Kolikrat za sebou se vysle zprava pro restar enumerace
#define		EXCHANGE_ID_FORCE_TEXT		("_FORCE_ID_EXCHANGE_")
#define		EXCHANGE_ID_FORCE_TEXT_LEN	(19)

#define		REPEAT_TRANSFER				(3)		// Kolikrat se ma opakovat cely prenos od znova kdyz dojde k chybe (tj. treba cely JSON, cela binarka, ne packet)


//#define		SHORT_ID_BASE_ADD			((int16_t)0x0000)
#define 	SHORT_ID_YODA				((int16_t)0x00F0)
#define 	SHORT_ID_DEV_DEF			((int16_t)0x00FF)	// Adresa device po zapnuti napajeni.
#define 	SHORT_ID_DEV_ENUM			((int16_t)0x00FA)	// Adresa device pouzivana pri procesu enuemrace.
#define 	SHORT_ID_DEV_DISABLE		((int16_t)0x00FB)	// Adresa device pri odmitnute enumeraci Yodou.
#define 	SHORT_ID_BROADCAST			((int16_t)0x00FC)	//


#if DATA_RX_SIZE_BUFF/2 < (PCKT_SIZE_DATA * PCKT_ACK_EVERY)
	#pragma message ( "Unsafe PCKT_ACK_EVERY count (too high value)." )
#endif

#if DATA_RX_SIZE_BUFF < (PCKT_SIZE_DATA * PCKT_ACK_EVERY)
	#error Value PCKT_ACK_EVERY too high (higher than DATA_RX_SIZE_BUFF)

#endif

#if TIMEOUT_ATTEMPT_CNT < 8
	#error Value TIMEOUT_ATTEMPT_CNT low. Function clear_rx_pckt_buff may be called to often.
#endif



/*enum DataTypes {
	TYPE_USER_DATA = 0,
	TYPE_EXCHANGE_ID,
	TYPE_EXCHANGE_FORCE,
	TYPE_BINARY_FIRMWARE,
	TYPE_BINARY_BOOT,
	TYPE_ERROR_STATE
};*/


enum TxFailedCodes {
	TX_ERR_OK = 0, 				// Zprava odeslana v poradku (kod se nepouziva)
	TX_ERR_MSG_NOT_SAVED, 		// Zarizeni adresovane ve zprave nema status "saved" == true, zprava se zahodi
	TX_ERR_MSG_UNKNOWN_ITF, 	// Adresovane zarizeni nema znamy interface (RS485/NRF), zprava se zahodi
	TX_ERR_MSG_INVALID,			// Takova zprava je chybna svym obsahem, tj. napr. topic name ma delku 0
	TX_ERR_MSG_NOT_ENUMERATED,	// Zprava nemohla byt odeslana, protoze device neni enumerovan.
	TX_ERR_MSG_DEV_NOT_IN_LIST, // Adresovane zarizeni vubec neni v device listu, zprava se zahodi.
	TX_ERR_BASE_LVL				// Chyba pri odesilani na nizsi vrstve (zarizeni se odpojilo, dusledek kolize na sbernici, atp)
};


enum OverflowCodes {
	OVERFLOW_ERR_OK = 0, 		// Zadne preteceni bufferu v protokolu (kod se nepouziva)
	OVERFLOW_ERR_PLUS_LVL, 		// Buffery pretekly na "Plus" vrstve protokolu, doslo ke ztrate dat
	OVERFLOW_ERR_MSG_LVL		// Buffery pretekly na vyssi (Msg/Sender) vrstve protokolu, doslo ke ztrate dat
};


// Typy prenasenych binarek.
enum BIN_TYPE : uint8_t{
	BIN_TYPE_BOOT = 0,
	BIN_TYPE_FW,
	BIN_TYPE_BACK,
	BIN_TYPE_ERR
};


/*
// Polzky do promenne type v EnumerationStructTypeDef.
enum ENUM_PCKT_TYPE : uint8_t{
	ENUM_PCKT_TYPE_EN = 0, 					// Stav pro beznou enuemraci po startu zarizeni.
	ENUM_PCKT_TYPE_DIS,						// Prubeh ENUM_PCKT_TYPE_EN ma byt zakoncem zakazanim device.
	ENUM_PCKT_TYPE_BROADCAST_BRUTE,			// Vynutim si opakovani enumerace vsech device najednou - enumerovane, neenumerovane, proste vsechny.
	ENUM_PCKT_TYPE_BROADCAST_SOFT,			// Vynutim si opakovani enumerace vsech device najednou - pouze ty NEenumerovane.
	ENUM_PCKT_TYPE_BROADCAST_DEF,			// Enumerace konkretniho zarizeni, pro ktere neznam short id..
	ENUM_PCKT_TYPE_UNICAST,					// Enumarce zarizeni se znamym short id
	ENUM_PCKT_TYPE_DEAD						// Pouziva se vubec aktivne?
};*/



// Nastaveni debugovacich vypisu
#define 	PRTCLDBG_STATE_MACHINE		0	// Debug behu stavove masiny
#define 	PRTCLDBG					1	// Debug vypis na nizsi urovni protokolu
#define		PRTCLDBG_CB					1	// Debug vypis pro callbacky protocolu.
#define		NEWPCKTDBG					1	// Debug pro veci okolo neveho pcktu
#define		SENDER_DBG					1
#define		SENDER_DEV_MAN_DBG			1
#define		SENDER_RADIO_MAN_DBG		1
#define		PROT_PLUS_DBG				1

#define		PROT_PLUS_ENUM_ENABLE		1	// Debug pro enuemraci
#define		PROT_PLUS_BIN_ENABLE		0



// Nastaveni debugovacich IO pinu
#define		IO_CLEAR_ENABLE				0
#define		IO_BYTE_ENABLE				0
#define		IO_BASE_PCKT_ENABLE			0
#define		IO_BASE_LVL_ENABLE			0


extern Serial pc;


#if PRTCLDBG

	//#define			BUSDBG(...);  		ByzanceLogger::debug(__VA_ARGS__);
	#define			BUSDBG(...);  		pc.printf(__VA_ARGS__);
#else
	#define			BUSDBG(...);		{}
#endif
#define				BUSDBG_ALL(...);  		pc.printf(__VA_ARGS__);



#if PRTCLDBG_CB
	//#define			BUSDBG_CB(...);  	ByzanceLogger::debug(__VA_ARGS__);
	#define			BUSDBG_CB(...);  	pc.printf(__VA_ARGS__);
#else
	#define			BUSDBG_CB(...);		{}
#endif



#if SENDER_DBG
	//#define			SENDER(...);	ByzanceLogger::log(__VA_ARGS__);
	#define			SENDER(...);		pc.printf(__VA_ARGS__);
#else
	#define			SENDER(...);	{}
#endif
#define			SENDER_ALL(...);		pc.printf(__VA_ARGS__);

#if SENDER_DEV_MAN_DBG
	//#define			SENDER_DEV_MAN(...);	ByzanceLogger::log(__VA_ARGS__);

	#define			SENDER_DEV_MAN(...);		pc.printf(__VA_ARGS__);
#else
	#define			SENDER_DEV_MAN(...);	{}
#endif
#define			SENDER_DEV_MAN_ALL(...);		pc.printf(__VA_ARGS__);


#if SENDER_RADIO_MAN_DBG
	//#define			SENDER_DEV_MAN(...);	ByzanceLogger::log(__VA_ARGS__);
	#define			SENDER_RADIO_MAN_(...);		pc.printf(__VA_ARGS__);

#else
	#define			SENDER_RADIO_MAN_(...);	{}
#endif
#define				SENDER_RADIO_MAN__ALL(...);		pc.printf(__VA_ARGS__);




#if PROT_PLUS_DBG
	#define			PROT_PLUS(...);		pc.printf(__VA_ARGS__);
#else
	#define			PROT_PLUS(...);	{}
#endif
#define				PROT_PLUS_ALL(...);		pc.printf(__VA_ARGS__);



#if PROT_PLUS_ENUM_ENABLE
	#define			PROT_PLUS_ENUM(...);		pc.printf(__VA_ARGS__);
#else
	#define			PROT_PLUS_ENUM(...);	{}
#endif


#if PROT_PLUS_BIN_ENABLE
	#define			PROT_PLUS_BIN(...);		pc.printf(__VA_ARGS__);
#else
	#define			PROT_PLUS_BIN(...);	{}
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


#if IO_BASE_LVL_ENABLE
    #define		IO_BASE_LVL(...)   	__VA_ARGS__
#else
	#define		IO_BASE_LVL(...)
#endif



#endif	// PROTOCOLDEFINITIONS_H_
