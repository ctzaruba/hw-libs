/*
 * ProtocolPckt.h
 *
 *  Created on: 12. 9. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLPCKT_H_
#define BYZANCE_PROTOCOLPCKT_H_

#include "mbed.h"
#include "byzance_debug.h"
#include "ByzanceLogger.h"

#ifndef PROT_PCKT_DEBUGGING
#define PROT_PCKT_DEBUGGING_LEVEL			DEBUG_LEVEL_NONE
#endif

#if PROT_PCKT_DEBUGGING
	#if PROT_PCKT_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define PROT_PCKT_LOG(...);			ByzanceLogger::log(__VA_ARGS__);
	#else
		#define PROT_PCKT_LOG(...);			{}
	#endif

	#if PROT_PCKT_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define PROT_PCKT_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define PROT_PCKT_ERROR(...);		{}
	#endif

	#if PROT_PCKT_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define PROT_PCKT_WARNING(...);		ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define PROT_PCKT_WARNING(...);		{}
	#endif

	#if PROT_PCKT_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define PROT_PCKT_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define PROT_PCKT_INFO(...);		{}
	#endif

	#if PROT_PCKT_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define PROT_PCKT_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define PROT_PCKT_DEBUG(...);		{}
	#endif

	#if PROT_PCKT_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define PROT_PCKT_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define PROT_PCKT_TRACE(...);		{}
	#endif

#else
	#define PROT_PCKT_LOG(...);				{}
	#define PROT_PCKT_ERROR(...);			{}
	#define PROT_PCKT_WARNING(...);			{}
	#define PROT_PCKT_INFO(...);			{}
	#define PROT_PCKT_DEBUG(...);			{}
	#define PROT_PCKT_TRACE(...);			{}
#endif



#define     PCKT_SIZE_ALL                        		((uint8_t)32)       // Fyzicka delka packetu na sbernici (v bytech)
#define     PCKT_SIZE_DATA                      		(24)       // Pocet datovych bytu v packetu.
#define     PCKT_ACK_LENGTH                        		((uint8_t)8)      	// Celkova delka datove casti ACK packetu.
#define     BASE_TRANSACTION_MAX_DATA_LEN        		((uint32_t) 511)    // Zalezi na potu bitu pro 'lenght' ve strkture vyse minus jedn, aby slo poslat i 0B


typedef union {
    struct {
            uint32_t bCRC:              8;				// CRC soucet - prvni pozice -> spoleha na to vypocet crc nize.
            uint32_t bDestID:           9;				// Short ID prijemce pcktu.
            uint32_t bSrcID:            9;				// Short ID odesilatele pcktu.
            uint32_t bIsAck:            1;				// Predstavuje tento pckt ACK?
            uint32_t bNeedAck:          1;				// Bude se transakce potvrzovat pres ACK?
            uint32_t bUnused:           2;

            uint32_t bTransLen:			9;				// Delka transakce [B].
            uint32_t pid:         		5;				// Packet ID; Index, kolikátý je packet vzhledem k transakci
            uint32_t bHopsCntr:         6;              // Pocitadlo skoku.
            uint32_t tid:    			12;				// Transaction ID; ID transakce

            uint8_t  data[PCKT_SIZE_DATA];				// Data samotna.
    } pckt;
    uint8_t  all[PCKT_SIZE_ALL];				// Cely pckt (data + hlavicka).
} BasePcktUnionTypeDef;

int16_t 	get_pckt_crc(const BasePcktUnionTypeDef * pPckt);
int16_t 	get_pckt_dest_id(const BasePcktUnionTypeDef * pPckt);
int16_t 	get_pckt_src_id(const BasePcktUnionTypeDef * pPckt);
bool 		is_pckt_ack(const BasePcktUnionTypeDef * pPckt);
bool 		get_pckt_need_ack(const BasePcktUnionTypeDef * pPckt);
uint16_t 	get_pckt_length(const BasePcktUnionTypeDef * pPckt);
int16_t 	get_pckt_index(const BasePcktUnionTypeDef * pPckt);
int16_t 	get_pckt_hops(const BasePcktUnionTypeDef * pPckt);
int16_t 	get_pckt_tid(const BasePcktUnionTypeDef * pPckt);


uint16_t 	get_pckt_cnt_all(uint16_t ulLength);
uint16_t 	get_pckt_cnt_all(const BasePcktUnionTypeDef * pPckt);
uint8_t 	calc_crc(const uint8_t* data, const uint16_t data_len);
uint8_t 	calc_crc(const BasePcktUnionTypeDef * pPckt);
uint8_t 	is_crc_valid(const BasePcktUnionTypeDef * pPckt);

bool		validate_ack(const BasePcktUnionTypeDef * pckt);

uint16_t	get_ack_num(const BasePcktUnionTypeDef * pckt);


#endif /* BYZANCE_PROTOCOLPCKT_H_ */





