/*
 * ProtocolPckt.h
 *
 *  Created on: 12. 9. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLPCKT_H_
#define BYZANCE_PROTOCOLPCKT_H_

#include "mbed.h"


#define 	PCKT_SIZE_ALL				(32)	// Fyzicka delka packetu na sbernici (v bytech)
#define		PCKT_SIZE_DATA				(24)	// Pocet datovych bytu v packetu.


typedef union {
	struct {
		uint32_t bcCRC:		 8;				// CRC soucet.

		uint32_t bDestID: 	 9;				// Short ID prijemce pcktu.
		uint32_t bSrcID: 	 9;				// Short ID odesilatele pcktu.
		uint32_t bType:  	 6;				// Typ prenasenych dat.
		uint32_t bDataLen: 	18;				// Delka prenasenych dat [B].
		uint32_t bPcktCntr: 14;				// Pocitadlo pcktu.

		uint8_t  pucData[PCKT_SIZE_DATA];	// Data samotna.
	} pckt;
	uint8_t  all[PCKT_SIZE_ALL];				// Cely pckt (data + hlavicka).
} BasePcktUnionTypeDef;




#endif /* BYZANCE_PROTOCOLPCKT_H_ */
