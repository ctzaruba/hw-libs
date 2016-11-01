/*
 * ProtocolPckt.h
 *
 *  Created on: 12. 9. 2016
 *      Author: Viktor
 */

#include "ProtocolPckt.h"


int16_t get_pckt_crc(const BasePcktUnionTypeDef * pPckt){
	return (int16_t) pPckt->pckt.bCRC;
}

int16_t get_pckt_dest_id(const BasePcktUnionTypeDef * pPckt){
	return (int16_t) pPckt->pckt.bDestID;
}

int16_t get_pckt_src_id(const BasePcktUnionTypeDef * pPckt){
	return (int16_t) pPckt->pckt.bSrcID;
}

bool get_pckt_is_ack(const BasePcktUnionTypeDef * pPckt){
	return pPckt->pckt.bIsAck== 1 ? true : false;
}

bool get_pckt_need_ack(const BasePcktUnionTypeDef * pPckt){
	return pPckt->pckt.bNeedAck == 1 ? true : false;
}

uint16_t get_pckt_length(const BasePcktUnionTypeDef * pPckt){
	return (uint16_t) pPckt->pckt.bDataLen;
}

int16_t get_pckt_cntr(const BasePcktUnionTypeDef * pPckt){
	return (int16_t) pPckt->pckt.bPcktCntr;
}

int16_t get_pckt_hops(const BasePcktUnionTypeDef * pPckt){
	return (int16_t) pPckt->pckt.bHopsCntr;
}

int16_t get_pckt_transaction_id(const BasePcktUnionTypeDef * pPckt){
	return (int16_t) pPckt->pckt.bTransactionId;
}




/**
 * Vraci pocet pcktu.
 *
 * Podle delky dat obsazene v pcktech, se spocita, na kolik pcktu jsou data rozdelena.
 * Vstupem je delka dat.
 */
uint16_t get_pckt_cnt_all(uint16_t ulLength) {
	uint16_t uiPcktCntAll = ulLength / ((uint16_t)PCKT_SIZE_DATA);

	if ((uiPcktCntAll * ((int16_t)PCKT_SIZE_DATA)) != ulLength) {
		uiPcktCntAll++;
	}

	//BUSDBG("NewGetPcktCntAll: %d\n", uiPcktCntAll);
	return (uint16_t)uiPcktCntAll;
}

/**
 * Vraci pocet pcktu.
 *
 * Podle delky dat obsazene v pcktech, se spocita, na kolik pcktu jsou data rozdelena.
 * Vstupem je struktura pcktu a z ni se taha polozka s delkou.
 */
uint16_t get_pckt_cnt_all(const BasePcktUnionTypeDef * pPckt){
	return get_pckt_cnt_all(get_pckt_length(pPckt));
}





/*
 * Spocita a vrati CRC.
 *
 * @param pucData
 * @param ucLength - pocet datovych bytu
 * @return vysledek
 */
uint8_t calc_crc(const uint8_t* data, const uint16_t data_len){
	uint8_t crc_calculated = 0xAA;

	//BUSDBG("CRC data: ");
	for(uint16_t i = 0; i < data_len; i++){
		crc_calculated ^= data[i];
		//BUSDBG("0x%02X, ", pucData[i] );
	}
	//BUSDBG("CRC result = 0x%02X\n", crc_calculated);
	return crc_calculated;
}


uint8_t calc_crc(const BasePcktUnionTypeDef * pPckt) {
	//return calc_crc(&((const uint8_t*)pPckt)[1], sizeof(BasePcktUnionTypeDef) - 1);
	return calc_crc(&(pPckt->all[1]), sizeof(BasePcktUnionTypeDef) - 1);

}


/**
* Spocita CRC a overi, jestli v CRC sedi s vypoctenym.
*
* @param pucData - data i s CRC bytem
* @param ucLength - pocet datovych bytu vcetne CRC bytu (tzn delka celeho paketu)
* @return 0/1
*/
uint8_t is_crc_valid(const BasePcktUnionTypeDef * pPckt) {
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
	return calc_crc(pPckt) == (uint8_t)(pPckt->pckt.bCRC) ? 1 : 0;
}



int16_t get_ackt_pckt_num(const BasePcktUnionTypeDef * pckt){
	// Pokud to neni ACk pckt, vracim chybu.
	if(pckt->pckt.bIsAck != 1){
		return -1;
	}

	// Zkontroluju delku, ptz ACk pckt ji ma konstantne definovanou.
	if(pckt->pckt.bDataLen != PCKT_ACK_LENGTH){
		return - 2;
	}

	// Zkontroluju datovy obsah ACK pcktu.
	if((pckt->pckt.data[0] != '*') || (pckt->pckt.data[1] != 'A') || (pckt->pckt.data[2] != 'C')
			|| (pckt->pckt.data[3] != 'K') || (pckt->pckt.data[4] != '*')){
		//BUSDBG((const char*)"ACk neplatne, SHORT ID get=%d, exp=%d\n", ((pucPcktData[5 + 7] << 8) + pucPcktData[6 + 7]), usExpectedShortId);
		return -3;	// ACK to neni, jsou to data
	}

	// ACK je validni, vratim jeho cislo.
	return (int16_t)((pckt->pckt.data[5] << 8) + pckt->pckt.data[6]);
}







