#if BYZANCE_SUPPORTS_PROTOCOL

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
	DigitalOut 				*iopckt;

public:


	// Konstruktor tridy
	ProtocolBasePckt(void){
		_usBytesReceived = 0;

		IO_BASE_PCKT(iopckt = new DigitalOut(X05, 0);)
	};


	/**
	 * Prevezme byte a ulozi ho do pcktu.
	 *
	 * @param ukladany byte do pcktu.
	 * @return Vraci 1, pokud pridany znak byl ten posledni z pcktu. Jinak 0.
	 */
	inline uint8_t add_byte(uint8_t ucByte){
		//BUSDBG_PCKT("ISR=0x%02x\n", ucByte);
		_uPckt.all[_usBytesReceived] = ucByte;	// Ulozim si novy znak


		/*IO_BASE_PCKT(
		if(_usBytesReceived < 10){
			for(uint8_t i = 0; i < 1; i++){
				iopckt->write(1);
				iopckt->write(0);
			}
		}else if(_usBytesReceived < 20){
			for(uint8_t i = 0; i < 2; i++){
				iopckt->write(1);
				iopckt->write(0);
			}
		}else if(_usBytesReceived < 30){
			for(uint8_t i = 0; i < 3; i++){
				iopckt->write(1);
				iopckt->write(0);
			}
		}
		)*/

		// Ukladany znak byl ten posledni?
		if(_usBytesReceived == (PCKT_SIZE_ALL - 1)){
			/*IO_BASE_PCKT(
			for(uint8_t i = 0; i < 4; i++){
				iopckt->write(1);
				iopckt->write(0);
			}
			)*/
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




	/**
	 * Vraci pointer na samotny datovy pckt.
	 */
	BasePcktUnionTypeDef * get_pckt(void){
		return &_uPckt;
	}


};



#endif /* BYZANCE_PROTOCOLBASEPCKT_H_ */

#endif /* BYZANCE_SUPPORTS_PROTOCOL */
