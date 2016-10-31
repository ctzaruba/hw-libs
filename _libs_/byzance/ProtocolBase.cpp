#include "ProtocolBase.h"


int16_t get_pckt_dest_id(const volatile BasePcktUnionTypeDef * pPckt){
	return (int16_t) pPckt->pckt.bDestID;
}

int16_t get_pckt_src_id(const volatile BasePcktUnionTypeDef * pPckt){
	return (int16_t) pPckt->pckt.bSrcID;
}

int16_t get_pckt_length(const volatile BasePcktUnionTypeDef * pPckt){
	return (int16_t) pPckt->pckt.bDataLen;
}


int16_t get_pckt_cntr(const volatile BasePcktUnionTypeDef * pPckt){
	return (int16_t) pPckt->pckt.bPcktCntr;
}


DataTypes get_data_type(const volatile BasePcktUnionTypeDef * pPckt){
	return (DataTypes) pPckt->pckt.bType;
}


uint16_t get_pckt_cnt_all(const volatile BasePcktUnionTypeDef * pPckt){
	uint16_t uiPcktDataLength = get_pckt_length(pPckt);
	uint16_t uiPcktCntAll = uiPcktDataLength / ((uint16_t) PCKT_SIZE_DATA);

	if ((uiPcktCntAll * ((uint16_t)PCKT_SIZE_DATA)) != uiPcktDataLength) {
		uiPcktCntAll++;
	}

	//BUSDBG("NewGetPcktCntAll: %d\n", uiPcktCntAll);
	return (uint16_t)uiPcktCntAll;
}



uint16_t get_pckt_cnt_all(uint16_t ulLength) {
	uint16_t uiPcktCntAll = ulLength / ((uint16_t)PCKT_SIZE_DATA);

	if ((uiPcktCntAll * ((int16_t)PCKT_SIZE_DATA)) != ulLength) {
		uiPcktCntAll++;
	}

	//BUSDBG("NewGetPcktCntAll: %d\n", uiPcktCntAll);
	return (uint16_t)uiPcktCntAll;
}


 /**
	* Spocita a vrati CRC.
	*
	* @param pucData
	* @param ucLength - pocet datovych bytu
	* @return vysledek
	*/
uint8_t calc_crc(const volatile uint8_t* pucData, const uint16_t ucLength){
	uint8_t ucCrcCalculated = 0xAA;
	uint16_t i;

	//BUSDBG("CRC data: ");
	for(i = 0; i < ucLength; i++){
		ucCrcCalculated += pucData[i];
		//BUSDBG("0x%02X, ", pucData[i] );
	}
	//BUSDBG("\n");
	return ucCrcCalculated;
}


uint8_t calc_crc(const volatile BasePcktUnionTypeDef * pPckt) {
	return calc_crc(&((const volatile uint8_t*)pPckt)[1], sizeof(BasePcktUnionTypeDef) - 1);
}

/**
* Spocita CRC a overi, jestli v CRC sedi s vypoctenym.
*
* @param pucData - data i s CRC bytem
* @param ucLength - pocet datovych bytu vcetne CRC bytu (tzn delka celeho paketu)
* @return 0/1
*/
uint8_t is_crc_valid(const volatile BasePcktUnionTypeDef * pPckt) {
	/*BasePcktUnionTypeDef  pPcktLoc;

	BUSDBG("Inside\n");

	for(uint8_t i = 0; i < 32; i++){
		BUSDBG("0x%02X, ", pPckt->all[i]);
	}
	BUSDBG("\n");

	memcpy(&pPcktLoc, (const void*)pPckt, 32);
	BUSDBG("bDestID=%d\n", pPcktLoc.pckt.bDestID);
	BUSDBG("bSrcID=%d\n", pPcktLoc.pckt.bSrcID);
	BUSDBG("bDataLen=%d\n", pPcktLoc.pckt.bDataLen);
	BUSDBG("bPcktCntr=%d\n", pPckt->pckt.bPcktCntr);
	BUSDBG("bType=%d\n", pPckt->pckt.bType);
	BUSDBG("bcCRC=%d\n", pPckt->pckt.bcCRC);*/


	// Pozor na to, ze CRC je drzeno v nultem bytu a proto se CRC pocita od prvniho bytu.
	return calc_crc(pPckt) == (uint8_t)(pPckt->pckt.bcCRC) ? 1 : 0;
}



/*
 * Pokud je ACK packet v poradku, vrati nulu. Pokud chyba, vraci 1.
 * @param pucPcktData - pointer na cely packet
 * @param uiExpectedCntr - overovane cislo packetu
 *
 */
int16_t validate_ack_pckt(const volatile BasePcktUnionTypeDef * pPckt, uint16_t uiExpectedCntr) {
	//BUSDBG((const char*)"RCVD ACK: %c,%c,%c,0x%02X,0x%02X", pucPcktData[0],pucPcktData[1],pucPcktData[2],pucPcktData[3],pucPcktData[4]);

	if(((pPckt->pckt.pucData[0] != 'A') || (pPckt->pckt.pucData[1] != 'C') || (pPckt->pckt.pucData[2] != 'K')) || ((((pPckt->pckt.pucData[3] << 8) + pPckt->pckt.pucData[4]) != uiExpectedCntr))){
		//BUSDBG("RCVD ACK: %c,%c,%c,0x%02X,0x%02X", pucPcktData[0],pucPcktData[1],pucPcktData[2],pucPcktData[3],pucPcktData[4]);
		return (int16_t)((pPckt->pckt.pucData[3] << 8) + pPckt->pckt.pucData[4]);
	}
	return -1;
}


/**
 * Zkontroluje, jestli packet splnuje strukturu ACK packetu a vraci cislo potvrzovaneho datoveho packetu.
 * Offset 7 je posun v packetu na datovou cast, jednotlive byty pak odpovidaji strukture definovane v CreateAckPckt()
 * @param pucPcktData - pointer na cely packet
 */
int16_t get_ackt_pckt_num(const volatile BasePcktUnionTypeDef * pPckt, uint16_t usExpectedShortId){
	//BUSDBG((const char*)"RCVD ACK: %c,%c,%c,0x%02X,0x%02X", pucPcktData[0],pucPcktData[1],pucPcktData[2],pucPcktData[3],pucPcktData[4]);

	if(((pPckt->pckt.pucData[0] != 'A') || (pPckt->pckt.pucData[1] != 'C') || (pPckt->pckt.pucData[2] != 'K'))
			|| (get_pckt_length(pPckt) != PCKT_ACK_LENGTH)){

		//BUSDBG((const char*)"ACk neplatne, SHORT ID get=%d, exp=%d\n", ((pucPcktData[5 + 7] << 8) + pucPcktData[6 + 7]), usExpectedShortId);
		return -1;	// ACK to neni, jsou to data
	}

	if((((pPckt->pckt.pucData[3] << 8) + pPckt->pckt.pucData[4]) != usExpectedShortId)){
		BUSDBG((const char*)"ACk neplatne, SHORT ID get=%d, exp=%d\n", ((pPckt->pckt.pucData[3] << 8) + pPckt->pckt.pucData[4]), usExpectedShortId);
		return -2;	// Je to sice ACK, ale ne muj
	}
	return (int16_t)((pPckt->pckt.pucData[5] << 8) + pPckt->pckt.pucData[6]);
}

int16_t get_ackt_pckt_num_pure(const volatile BasePcktUnionTypeDef * pPckt){
	if(((pPckt->pckt.pucData[0] != 'A') || (pPckt->pckt.pucData[1] != 'C') || (pPckt->pckt.pucData[2] != 'K'))
			|| (get_pckt_length(pPckt) != PCKT_ACK_LENGTH)){

		//BUSDBG((const char*)"ACk neplatne, SHORT ID get=%d, exp=%d\n", ((pucPcktData[5 + 7] << 8) + pucPcktData[6 + 7]), usExpectedShortId);
		return -1;	// ACK to neni, jsou to data
	}
	return (int16_t)((pPckt->pckt.pucData[5] << 8) + pPckt->pckt.pucData[6]);
}

/**
 * Funkce vytvori jeden datovy packet s definovanou strukturou.
 * @param pucPckt - pointer na misto v pameti, kam bude vysledny packet ulozen
 * @param uiID - Short ID prijemce dat
 * @param uiLenLength - celkova delka dat (napric vsemi packetu, kdyz jsou data rozdelena na vice packetu), v Bytech
 * @param uiLenCntr - pocitadlo packetu, tj. poradove cislo packetu. Zacina od nuly.
 * @param pucData - pointer na cista data k odeslani
 * @param uiDataLength - kolik z cistych dat se nakopiruje do packetu (pozor, ma vliv na delku packetu a nejde o celkovou delku dat)
 * @param ucType - typ prenasenych dat
 */
void create_data_pckt(BasePcktUnionTypeDef * pckt, int16_t dst_id, int16_t src_id, const uint8_t* data, uint16_t data_len, uint32_t pckt_cntr, DataTypes data_type) {
	// Naplnim strukturu pcktu.
	pckt->pckt.bDestID = dst_id;
	pckt->pckt.bSrcID = src_id;
	pckt->pckt.bDataLen = data_len;
	pckt->pckt.bPcktCntr = pckt_cntr;
	pckt->pckt.bType = data_type;
	memcpy(pckt->pckt.pucData, data, PCKT_SIZE_DATA);	// Prekopiruju vlastni data.
	pckt->pckt.bcCRC = calc_crc(pckt);						// Dopocitam CRC.

	/*BUSDBG("bDestID=%d/%d\n", (uint16_t)sPckt.bDestID, uiDestID);
	BUSDBG("bSrcID=%d/%d\n", sPckt.bSrcID, uiSrcID);
	BUSDBG("bDataLen=%d/%d\n", sPckt.bDataLen, uiDataLen);
	BUSDBG("bPcktCntr=%d/%d\n", sPckt.bPcktCntr, uiPcktCntr);
	BUSDBG("bType=%d/%d\n", sPckt.bType, (uint8_t)ucType);
	BUSDBG("bcCRC=%d\n", sPckt.bcCRC);
	BUSDBG("-------------\n");*/
	BUSDBG("CREATE PCKT: SrcID=0x%04X, DestID=0x%04X, pcktCntr=%03d, len=%d\n", src_id, dst_id, pckt->pckt.bPcktCntr, data_len);
}


/**
 * Funkce vygeneruje ACK packet dle zadanych parametru.
 * Struktura packetu je stejna jako u ostatnich packetu, jen datova cast je touto funkci definovana.
 * @param pucPckt - pointer na misto v pameti, kam bude vysledny packet ulozen
 * @param uiID - short ID odesilatele ACK
 * @param uiRxExpectedPcktNum - cislo packetu, na ktery posilam ACK (= uiLenCntr potvrzovaneho pcktu)
 * @param ucType - typ prenasenych dat
 */
void create_ack_pckt(BasePcktUnionTypeDef * sPckt, int16_t uiDestID, int16_t uiSrcID, uint32_t uiRxExpectedPcktNum, DataTypes ucType){
		static uint8_t pucTxt[PCKT_SIZE_DATA];

		pucTxt[0] = 'A';
		pucTxt[1] = 'C';
		pucTxt[2] = 'K';
		pucTxt[3] = (uint8_t) ((uiSrcID >> 8) & 0xFF);   // MSB;
		pucTxt[4] = (uint8_t) ((uiSrcID >> 0) & 0xFF);
		pucTxt[5] = (uint8_t) ((uiRxExpectedPcktNum >> 8) & 0xFF);   // MSB;
		pucTxt[6] = (uint8_t) ((uiRxExpectedPcktNum >> 0) & 0xFF);
		pucTxt[7] = 0;	// Dal uz muze byt cokoliv
		BUSDBG("ACK-");
		create_data_pckt(sPckt, uiDestID, uiSrcID, pucTxt, PCKT_ACK_LENGTH, 0, ucType);
}





