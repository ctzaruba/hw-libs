/*
 * ProtocolDefinitions.h
 *
 *  Created on: 30. 6. 2016
 *      Author: Viktor
 */


#ifndef PROTOCOLDEFINITIONS_H_
#define PROTOCOLDEFINITIONS_H_


														// MCU na wrlskit 2g STM32F030CC, tzn. page size = 2kB, 32kB RAM, 256kB FLASH

#define		TIMEOUT_RX_CLEAR_BUFF		(70)	// [ms] - cas k vymazani rx bufferu
#define		TIMEOUT_TX_REPEAT_DELAY		(90)	// [ms] - cas, po kterem jsou poprve zopakovana data (= cas na prijmuti ACK packetu), musi byt delsi nez na mazani bufferu
#define		TIMEOUT_TX_REPEAT_PERIOD	(40)	// [ms] - cas mezi znovu vyslanim opakovanych dat
#define 	TIMEOUT_ATTEMPT_CNT			(5)		// Kolikrat se pokusim zopakovat zpravu nez se na to vykaslu (!!! min. 2 !!!)

#define		TIMEOUT_BUS_IDLE			(20)	// [ms] - doba, po kterou musi byt na sbernici klid, aby mohl zacit dalsi prenos.
#define		TIMEOUT_BUS_IDLE_SHORT		(TIMEOUT_BUS_IDLE - 5)


#define 	EXCHANGE_ID_FORCE_CNT		(3)		// Kolikrat za sebou se vysle zprava pro restar enumerace
#define		EXCHANGE_ID_FORCE_TEXT		("_FORCE_ID_EXCHANGE_")
#define		EXCHANGE_ID_FORCE_TEXT_LEN	(19)

#define		REPEAT_TRANSFER				(3)		// Kolikrat se ma opakovat cely prenos od znova kdyz dojde k chybe (tj. treba cely JSON, cela binarka, ne packet)


#define 	SHORT_ID_YODA				((int16_t)0x00F0)
#define 	SHORT_ID_DEV_DEF			((int16_t)0x00FF)	// Adresa device po zapnuti napajeni.
#define 	SHORT_ID_DEV_ENUM			((int16_t)0x00FA)	// Adresa device pouzivana pri procesu enuemrace.
#define 	SHORT_ID_DEV_DISABLE		((int16_t)0x00FB)	// Adresa device pri odmitnute enumeraci Yodou.
#define 	SHORT_ID_BROADCAST			((int16_t)0x00FC)	//



#define PLUS_SEND_BIN_WAIT					((uint32_t)30)		// Doba, po kterou Plus vrstva ceka nez vysle dalsi balik binarky - ucel: aby i ostatni Device meli po cas prenosu binarky sanci neco poslat.





#if DATA_RX_SIZE_BUFF/2 < (PCKT_SIZE_DATA * PCKT_ACK_EVERY)
	#pragma message ( "Unsafe PCKT_ACK_EVERY count (too high value)." )
#endif

#if DATA_RX_SIZE_BUFF < (PCKT_SIZE_DATA * PCKT_ACK_EVERY)
	#error Value PCKT_ACK_EVERY too high (higher than DATA_RX_SIZE_BUFF)

#endif



enum TxFailedCodes {
	TX_ERR_OK = 0, 				// Zprava odeslana v poradku (kod se nepouziva)
	TX_ERR_MSG_NOT_SAVED, 		// Zarizeni adresovane ve zprave nema status "saved" == true, zprava se zahodi
	TX_ERR_MSG_UNKNOWN_ITF, 	// Adresovane zarizeni nema znamy interface (RS485/NRF), zprava se zahodi
	TX_ERR_MSG_INVALID,			// Takova zprava je chybna svym obsahem, tj. napr. topic name ma delku 0
	TX_ERR_MSG_TOO_LONG,		// Takova zprava je prilis dlouha na to, aby ji Sender a jeho vrstvy zpracovali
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
	BIN_PHASE
};

// Typy prenasenych binarek.
enum BIN_PHASE : uint8_t{
	BIN_PHASE_ERASE = 0,
	BIN_PHASE_CLEANED,
	BIN_PHASE_UPLOAD,
	BIN_PHASE_ERR
};





#endif	// PROTOCOLDEFINITIONS_H_
