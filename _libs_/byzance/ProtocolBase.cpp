#if BYZANCE_SUPPORTS_PROTOCOL

//#include "ProtocolBase.h"
#include "ProtocolPckt.h"
#include "ProtocolBase.h"
#include "ProtocolDefinitions.h"


/**
 * Funkce vytvori jeden datovy packet s definovanou strukturou.
 * @param pucPckt - pointer na misto v pameti, kam bude vysledny packet ulozen
 * @param uiID - Short ID prijemce dat
 * @param uiLenLength - celkova delka dat (napric vsemi packetu, kdyz jsou data rozdelena na vice packetu), v Bytech
 * @param uiLenCntr - pocitadlo packetu, tj. poradove cislo packetu. Zacina od nuly.
 * @param pucData - pointer na cista data k odeslani
 * @param uiDataLength - kolik z cistych dat se nakopiruje do packetu (pozor, ma vliv na delku packetu a nejde o celkovou delku dat)
 */
void create_data_pckt(BasePcktUnionTypeDef * pckt, int16_t dest_id, int16_t src_id, const uint8_t* data, uint16_t data_len, uint16_t pckt_cntr, bool is_ack, bool need_ack, int16_t hops_cntr, int16_t transaction_id){
	// Naplnim strukturu pcktu.
	pckt->pckt.bDestID = dest_id;
	pckt->pckt.bSrcID = src_id;
	pckt->pckt.bIsAck = is_ack ? 1 : 0;
	pckt->pckt.bNeedAck = need_ack ? 1 : 0;

	pckt->pckt.bDataLen = data_len;
	pckt->pckt.bPcktCntr = pckt_cntr;
	pckt->pckt.bHopsCntr = hops_cntr;
	pckt->pckt.bTransactionId = transaction_id;

	memcpy(pckt->pckt.data, data, PCKT_SIZE_DATA);	// Prekopiruju vlastni data.
	pckt->pckt.bCRC = calc_crc(pckt);				// Dopocitam CRC.

	/*BUSDBG("bDstID=%d/%d\n", (uint16_t)sPckt.bDestID, uiDestID);
	BUSDBG("bSrcID=%d/%d\n", sPckt.bSrcID, uiSrcID);
	BUSDBG("bDataLen=%d/%d\n", sPckt.bDataLen, uiDataLen);
	BUSDBG("bPcktCntr=%d/%d\n", sPckt.bPcktCntr, uiPcktCntr);
	BUSDBG("bType=%d/%d\n", sPckt.bType, (uint8_t)ucType);
	BUSDBG("bcCRC=%d\n", sPckt.bcCRC);
	BUSDBG("-------------\n");*/
	PROT_BASE_INFO("CREATE PCKT: SrcID=0x%04X, DestID=0x%04X, pcktCntr=%03d, len=%d, Hops=%02d, TID=%03d\n", src_id, dest_id, pckt->pckt.bPcktCntr, data_len, hops_cntr, transaction_id);
}


/**
 * Funkce vygeneruje ACK packet dle zadanych parametru.
 * Struktura packetu je stejna jako u ostatnich packetu, jen datova cast je touto funkci definovana.
 * @param pucPckt - pointer na misto v pameti, kam bude vysledny packet ulozen
 * @param uiID - short ID odesilatele ACK
 * @param ack_pckt_num - cislo packetu, na ktery posilam ACK (tj. potvrzuju pckt c. 5, poslu zde 5)
 */
void create_ack_pckt(BasePcktUnionTypeDef * pckt, int16_t dest_id, int16_t src_id, int16_t ack_pckt_num, int16_t hops_cntr, int16_t transaction_id){
	static uint8_t ack_data[PCKT_SIZE_DATA];
	char pole[24];

	sprintf(pole, "%04dsrc%02X,dst%02X", transaction_id, src_id, dest_id);

	ack_data[0] = '*';	// Cela ACK data maji delku PCKT_ACK_LENGTH
	ack_data[1] = 'A';
	ack_data[2] = 'C';
	ack_data[3] = 'K';
	ack_data[4] = '*';
	ack_data[5] = (uint8_t) ((ack_pckt_num >> 8) & 0xFF);   // MSB;
	ack_data[6] = (uint8_t) ((ack_pckt_num >> 0) & 0xFF);


	memcpy(&ack_data[7], pole, strlen(pole));	// fixme jen pro debug

	ack_data[7 + strlen(pole)] = 0;	// Dal uz muze byt cokoliv
	PROT_BASE_INFO("ACK-");

	create_data_pckt(pckt, dest_id, src_id, ack_data, PCKT_ACK_LENGTH, 0, true, false, hops_cntr, transaction_id);
}

#endif

