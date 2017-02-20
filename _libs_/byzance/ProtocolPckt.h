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
#define		PCKT_ACK_LENGTH				(8)		// Celkova delka datove casti ACK packetu.


/*
typedef union {
	struct {
		uint32_t bcCRC:		 8;				// CRC soucet.

		uint32_t bDestID: 	 9;				// Short ID prijemce pcktu.
		uint32_t bSrcID: 	 9;				// Short ID odesilatele pcktu.
		uint32_t bType:  	 6;				// Typ prenasenych dat.
		uint32_t bDataLen: 	18;				// Delka prenasenych dat [B].
		uint32_t bPcktCntr: 14;				// Pocitadlo pcktu.

		uint8_t  pucData[PCKT_SIZE_DATA];	// Data samotna.
	} pckt_OLD;
	uint8_t  all[PCKT_SIZE_ALL];				// Cely pckt (data + hlavicka).
} BasePcktUnionTypeDef_OLD;
*/

typedef union {
    struct {
            uint32_t bCRC:              8;				// CRC soucet - prvni pozice -> spoleha na to vypocet crc nize.
            uint32_t bDestID:           9;				// Short ID prijemce pcktu.
            uint32_t bSrcID:            9;				// Short ID odesilatele pcktu.
            uint32_t bIsAck:            1;				// Predstavuje tento pckt ACK?
            uint32_t bNeedAck:          1;				// Bude se transakce potvrzovat pres ACK?
            uint32_t bUnused:           2;

            uint32_t bDataLen:          9;				// Delka prenasenych dat [B].
            uint32_t bPcktCntr:         5;				// Pocitadlo pcktu.
            uint32_t bHopsCntr:         6;              // Pocitadlo skoku.
            uint32_t bTransactionId:    12;				// ID transakce

            uint8_t  data[PCKT_SIZE_DATA];				// Data samotna.
    } pckt;
    uint8_t  all[PCKT_SIZE_ALL];				// Cely pckt (data + hlavicka).
} BasePcktUnionTypeDef;

#define BASE_TRANSACTION_MAX_DATA_LEN		((uint32_t) 511)	// Zalezi na potu bitu pro 'lenght' ve strkture vyse minus jedn, aby slo poslat i 0B



int16_t 	get_pckt_crc(const BasePcktUnionTypeDef * pPckt);
int16_t 	get_pckt_dest_id(const BasePcktUnionTypeDef * pPckt);
int16_t 	get_pckt_src_id(const BasePcktUnionTypeDef * pPckt);
bool 		is_pckt_ack(const BasePcktUnionTypeDef * pPckt);
bool 		get_pckt_need_ack(const BasePcktUnionTypeDef * pPckt);
uint16_t 	get_pckt_length(const BasePcktUnionTypeDef * pPckt);
int16_t 	get_pckt_cntr(const BasePcktUnionTypeDef * pPckt);
int16_t 	get_pckt_hops(const BasePcktUnionTypeDef * pPckt);
int16_t 	get_pckt_tid(const BasePcktUnionTypeDef * pPckt);


uint16_t 	get_pckt_cnt_all(uint16_t ulLength);
uint16_t 	get_pckt_cnt_all(const BasePcktUnionTypeDef * pPckt);
uint8_t 	calc_crc(const uint8_t* data, const uint16_t data_len);
uint8_t 	calc_crc(const BasePcktUnionTypeDef * pPckt);
uint8_t 	is_crc_valid(const BasePcktUnionTypeDef * pPckt);

int16_t 	get_ackt_pckt_num(const BasePcktUnionTypeDef * pckt);



#endif /* BYZANCE_PROTOCOLPCKT_H_ */





