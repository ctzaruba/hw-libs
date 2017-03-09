/*
 * ProtocolPlusCommon.h
 *
 *  Created on: 8. 3. 2017
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLPLUSCOMMON_H_
#define BYZANCE_PROTOCOLPLUSCOMMON_H_


#include "devlist_structs.h"



// Nevyjssi obecne stavy teto vrstvy.
enum PLUS_STATE : uint8_t{
	PLUS_STATE_READY = 0, 		// Volno, nevysila ani neprijima.
	PLUS_STATE_BUSY_TX,			// Obsazeno vysilanim.
	PLUS_STATE_BUSY_RX			// Obsazeno prijmem.
};

// Typy prenasecnyhc transakci
enum PLUS_DATA_TYPE : uint8_t{
	PLUS_TYPE_USER = 0, 		// Bezna data - komunikace Homer - Yoda -Device a zpet.
	PLUS_TYPE_ENUM = 1,			// Data procesu enumerace.
	PLUS_TYPE_BIN = 2,			// Data pro odesilani binarky.
	PLUS_TYPE_BEACON = 3,		// Data beacon manageru.
	PLUS_TYPE_PING = 4			// Data ping manageru.
};



typedef union PlusHeadStruct{
    struct plus_head{
    	uint32_t bCRC:             		8;				// CRC soucet -  musi byt prvni, aby byl prvni v all poli
		uint32_t bType:           		4;				// Typ dat v prenosu.
		uint32_t bLen:			  		20;				// Delka dat
	} item;
    uint8_t  							all[sizeof(plus_head)];
} PlusHeadStructTypeDef;




// Datova transakce pro prenaseni beaconu a pingu.
typedef union ServiceTransactionStruct{
	struct{
		PlusHeadStructTypeDef		head;

		uint32_t					address;		// Adresa, na ktere s bude nove komunikovat.
		uint8_t 					index;			// Informace o tom, po kolikate tuto informaci posilam.
	} item;
    uint8_t  						all[8 + sizeof(PlusHeadStructTypeDef)];			// Ma to 8B cele, rika GCC.
} ServiceTransactionStructTypeDef;


// #########################################################################
// ###
// ### PRENOS USER
// ###
// #########################################################################
// Hlavni union pro user data
typedef union UserTransactionStruct{
	struct{
		PlusHeadStructTypeDef			head;	// Musi byt prvni kvuli CRC na 1. bytu
		uint8_t 						data[BASE_TRANSACTION_MAX_DATA_LEN - sizeof(PlusHeadStructTypeDef)];
	} item;
    uint8_t  							all[BASE_TRANSACTION_MAX_DATA_LEN];
} UserTransactionStructTypeDef;





char * print_itf(const ItfEnum_TypeDef itf){
	static char pole[20];

	switch(itf){
		case ITF_NRF:
			sprintf(pole, "NRF");
			break;
		case ITF_RS485:
			sprintf(pole, "485");
			break;
		case ITF_ERROR:
			sprintf(pole, "ITF_ERROR");
			break;
		case ITF_UNKNOWN:
			sprintf(pole, "ITF_UNKNOWN");
			break;
		default:
			sprintf(pole, "ERR: ITF default");

	}
	return pole;
}

char * print_data_type(const PLUS_DATA_TYPE type){
	static char pole[35];

	switch(type){
		case PLUS_TYPE_USER:
			sprintf(pole, "TYPE_USER\n");
			break;
		case PLUS_TYPE_ENUM:
			sprintf(pole,"TYPE_ENUM\n");
			break;
		case PLUS_TYPE_BIN:
			sprintf(pole, "TYPE_BIN\n");
			break;
		case PLUS_TYPE_BEACON:
			sprintf(pole, "TYPE_BEACON\n");
			break;
		case PLUS_TYPE_PING:
			sprintf(pole, "TYPE_PING\n");
			break;
		default:
			sprintf(pole, "ERR: invalid data typ (%d)\n");
	}
	return pole;
}



#endif /* BYZANCE_PROTOCOLPLUSCOMMON_H_ */
