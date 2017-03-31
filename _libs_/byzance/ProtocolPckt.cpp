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

bool is_pckt_ack(const BasePcktUnionTypeDef * pPckt){
	return pPckt->pckt.bIsAck == 1 ? true : false;
}

bool get_pckt_need_ack(const BasePcktUnionTypeDef * pPckt){
	return pPckt->pckt.bNeedAck == 1 ? true : false;
}

uint16_t get_pckt_length(const BasePcktUnionTypeDef * pPckt){
	return (uint16_t) pPckt->pckt.bTransLen;
}

int16_t get_pckt_index(const BasePcktUnionTypeDef * pPckt){
	return (int16_t) pPckt->pckt.pid;
}

int16_t get_pckt_hops(const BasePcktUnionTypeDef * pPckt){
	return (int16_t) pPckt->pckt.bHopsCntr;
}

int16_t get_pckt_tid(const BasePcktUnionTypeDef * pPckt){
	return (int16_t) pPckt->pckt.tid;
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

	uint8_t crc_calc;

	if(pPckt->pckt.bCRC != calc_crc(pPckt)){
		PROT_PCKT_WARNING("PCKT: is_crc_valid: rcvd=0x%02X != calc=0x%02X\n", pPckt->pckt.bCRC, calc_crc(pPckt));
		return 0;
	}

	return  1;
}

/*
 * @return true iff ACK==OK
 */
bool validate_ack(const BasePcktUnionTypeDef * pckt){
	// Pokud to neni ACk pckt, vracim chybu.
	if(pckt->pckt.bIsAck != 1){
		return 0;
	}

	PROT_PCKT_TRACE("PCKT: validate_ack: is ACK flag\n");

	// Zkontroluju delku, ptz ACk pckt ji ma konstantne definovanou.
	if(pckt->pckt.bTransLen != PCKT_ACK_LENGTH){
		PROT_PCKT_TRACE("PCKT: validate_ack: len!=%d\n", PCKT_ACK_LENGTH);
		return 0;
	}

	PROT_PCKT_TRACE("PCKT: validate_ack: len=%d\n", PCKT_ACK_LENGTH);

	// data zacinaji prefixem *ACK*
	if(strncmp((char*)pckt->pckt.data, "*ACK*", 5)!=0){
		PROT_PCKT_WARNING("PCKT: validate_ack: prefix not matched\n");
		return 0;
	}

	PROT_PCKT_TRACE("PCKT: validate_ack: prefix OK, ACK validated successfully\n");

	// ACK je validni
	return 1;
}

uint16_t get_ack_num(const BasePcktUnionTypeDef * pckt){
	return (uint16_t)((pckt->pckt.data[5] << 8) + pckt->pckt.data[6]);
}





