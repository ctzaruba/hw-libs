#include "ProtocolBasePcktBuff.h"
#include "ProtocolDefinitions.h"
#include "ByzanceLogger.h"



// Konstruktor tridy
ProtocolBasePcktBuff::ProtocolBasePcktBuff(void){
	_usCntr = 0;
	_bBusy = false;
}


/**
 * Prekopiruje (memcpy) si pckt do pameti bufferu.
 *
 * @return Vraci 0 po uspesnem pridani pcktu. Jinak 1.
 */
uint8_t ProtocolBasePcktBuff::add(const BasePcktUnionTypeDef * puPckt){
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
		//fixme pryc tento debug
		ByzanceLogger::error("ProtocolBasePcktBuff] ERROR: Add: nepridano, buffer plny %d/%d\n\n", get_used_cnt(), get_capacity());
		_bBusy = false;
		return 1;
	}

}


/**
 * Smaze veskera data z bufferu (realne: interne oznaci buffer za prazdny)
 */
void ProtocolBasePcktBuff::clear(void){
	_usCntr = 0;
}


/**
 * Pokud je buffer zaneprazdnen pridavanim novych pcktu, hlasi stav busy = true
 */
bool ProtocolBasePcktBuff::is_busy(void){
	return _bBusy;
}


/**
 * Vraci pointer na pckt na pozici ucIndex. Vracet pointer je bezpecne,
 * nebot tento buffer bude v pameti neustale a pckt nemuze byt v halde prepsan.
 *
 * @return 	pointer na dany pckt, kdyz neexistuje, vraci NULL
 */
BasePcktUnionTypeDef * ProtocolBasePcktBuff::get(uint8_t ucIndex){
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
uint8_t ProtocolBasePcktBuff::get_used_cnt(void){
	return _usCntr;
}

/**
 * Vraci celkovou kapacitu bufferu.
 *
 * @return 	kapacita bufferu
 */
uint8_t ProtocolBasePcktBuff::get_capacity(void){
	return BASE_PCKT_BUFF_SIZE;
}





