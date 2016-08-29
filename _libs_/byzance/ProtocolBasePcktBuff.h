/*
 * ProtocolBasePcktBuff.h
 *
 *  Created on: 10. 8. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLBASEPCKTBUFF_H_
#define BYZANCE_PROTOCOLBASEPCKTBUFF_H_



#define BASE_PCKT_BUFF_SIZE		((uint8_t) 8)



class ProtocolBasePcktBuff{
protected:
	BasePcktUnionTypeDef 	_puBuff[BASE_PCKT_BUFF_SIZE];
	uint8_t				 	_usCntr;
	bool					_bBusy;
public:


	// Konstruktor tridy
	ProtocolBasePcktBuff(void){
		_usCntr = 0;
		_bBusy = false;
	};


	/**
	 * Prekopiruje (memcpy) si pckt do pameti bufferu.
	 *
	 * @return Vraci 0 po uspesnem pridani pcktu. Jinak 1.
	 */
	uint8_t add(BasePcktUnionTypeDef * puPckt){
		_bBusy = true;

		// Pokud mam misto, pckt si prekopiruju.
		if(_usCntr < BASE_PCKT_BUFF_SIZE){
			memcpy((void *)&_puBuff[_usCntr], (const void*) puPckt, sizeof(BasePcktUnionTypeDef));
			_usCntr++;
			//BUSDBG_PCKT("[Add] Pridan pckt do bufferu, obsazeno %d/%d\n", get_used_cnt(), get_capacity());
			//BUSDBG_PCKT("bDestID=0x%04x, bSrcID=0x%04x\n", puPckt->pckt.bDestID, puPckt->pckt.bSrcID);
			_bBusy = false;
			return 0;
		}else{
			//BUSDBG_PCKT("[Add] nepridano, buffer plny, obsazeno %d/%d\n", get_used_cnt(), get_capacity());
			_bBusy = false;
			return 1;
		}

	}


	/**
	 * Smaze veskera data z bufferu (realne: interne oznaci buffer za prazdny)
	 */
	void clear(void){
		_usCntr = 0;
	}


	/**
	 * Pokud je buffer zaneprazdnen pridavanim novych pcktu, hlasi stav busy = true
	 */
	bool IsBusy(void){
		return _bBusy;
	}


	/**
	 * Vraci pointer na pckt na pozici ucIndex. Vracet pointer je bezpecne,
	 * nebot tento buffer bude v pameti neustale a pckt nemuze byt v halde prepsan.
	 *
	 * @return 	pointer na dany pckt, kdyz neexistuje, vraci NULL
	 */
	BasePcktUnionTypeDef * get(uint8_t ucIndex){
		if(ucIndex < get_used_cnt()){
			return &_puBuff[ucIndex];
		}else {
			return NULL;
		}
	}

	/**
	 * Vraci zaplnenost bufferu, tj. napr. vrati hodnotu 3 pro tri prvky v bufferu na indexech 0, 1 a 2.
	 *
	 * @return 	pocet plnych poziv v buffer
	 */
	uint8_t get_used_cnt(void){
		return _usCntr;
	}

	/**
	 * Vraci celkovou kapacitu bufferu.
	 *
	 * @return 	kapacita bufferu
	 */
	uint8_t get_capacity(void){
		return BASE_PCKT_BUFF_SIZE;
	}

};



#endif /* BYZANCE_PROTOCOLBASEPCKTBUFF_H_ */
