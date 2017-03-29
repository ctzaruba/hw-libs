/*
 * ProtocolBasePckt.h
 *
 *  Created on: 10. 8. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLBASEPCKT_H_
#define BYZANCE_PROTOCOLBASEPCKT_H_

#include "ProtocolPckt.h"

class ProtocolBasePckt{
protected:
	BasePcktUnionTypeDef 	_uPckt;
	uint16_t				_usBytesReceived;

public:

	// Konstruktor tridy
	ProtocolBasePckt(void){
		_usBytesReceived = 0;
	};


	/**
	 * Prevezme byte a ulozi ho do pcktu.
	 *
	 * @param ukladany byte do pcktu.
	 * @return Vraci 1, pokud pridany znak byl ten posledni z pcktu. Jinak 0.
	 */
	inline uint8_t add_byte(uint8_t ucByte){

		_uPckt.all[_usBytesReceived] = ucByte;	// Ulozim si novy znak

		// Ukladany znak byl ten posledni?
		if(_usBytesReceived == (PCKT_SIZE_ALL - 1)){

			return 1;
		}else{
			_usBytesReceived++;
			return 0;
		}
	}

	/**
	 * Vymaze pocitadlo znaku, tj. oznaci packet za prazdny.
	 */
	void clear(void){
		_usBytesReceived = 0;
	}

	uint32_t size(void){
		return _usBytesReceived;
	}

	/**
	 * Vraci pointer na samotny datovy pckt.
	 */
	BasePcktUnionTypeDef * get_pckt(void){
		return &_uPckt;
	}


};



#endif /* BYZANCE_PROTOCOLBASEPCKT_H_ */
