/*
 * ProtocolPlusCommon.h
 *
 *  Created on: 8. 3. 2017
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLPLUSCOMMON_H_
#define BYZANCE_PROTOCOLPLUSCOMMON_H_


#include "devlist_structs.h"
#include "ProtocolPckt.h"



// Nevyjssi obecne stavy teto vrstvy.
enum PLUS_STATE : uint8_t{
	PLUS_STATE_READY = 0, 		// Volno, nevysila ani neprijima.
	PLUS_STATE_BUSY_TX,			// Obsazeno vysilanim.
	PLUS_STATE_BUSY_RX			// Obsazeno prijmem.
};

// Typy prenasecnyhc transakci a zaroven hodnota urcije PRIORITU prenosu (nizsi cislo = vysi priorita).
// POZOR: nutne cislovat od nuly, slouzi k indexaci v poli
// POZOR: tato hodnota je soucasti prenasene transakce, kde je misto POUZE pro 4bity.
// POZOR: nize je define s poctem datovych typu, nutno drzet aktualni.
enum PLUS_DATA_TYPE : uint8_t{
	PLUS_TYPE_USER 		= 2, 		// Bezna data - komunikace Homer - Yoda -Device a zpet.
	PLUS_TYPE_ENUM 		= 1,		// Data procesu enumerace.
	PLUS_TYPE_BIN 		= 4,		// Data pro odesilani binarky.
	PLUS_TYPE_BEACON 	= 3,		// Data beacon manageru.
	PLUS_TYPE_PING 		= 0			// Data ping manageru.
};
#define PLUS_DATA_TYPE_CNT			((uint8_t)5)	// Pocet datovych typu transakci.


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



char * print_itf(const ItfEnum_TypeDef itf);
char * print_data_type(const PLUS_DATA_TYPE type);


#endif /* BYZANCE_PROTOCOLPLUSCOMMON_H_ */
