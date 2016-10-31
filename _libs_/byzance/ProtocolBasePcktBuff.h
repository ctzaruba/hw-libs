/*
 * ProtocolBasePcktBuff.h
 *
 *  Created on: 10. 8. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLBASEPCKTBUFF_H_
#define BYZANCE_PROTOCOLBASEPCKTBUFF_H_

#include "ProtocolPckt.h"

#define BASE_PCKT_BUFF_SIZE		((uint8_t) 8)


class ProtocolBasePcktBuff{
	protected:
		BasePcktUnionTypeDef 	_puBuff[BASE_PCKT_BUFF_SIZE];
		uint8_t				 	_usCntr;
		bool					_bBusy;

	public:
		ProtocolBasePcktBuff(void);

		uint8_t 				add(const BasePcktUnionTypeDef * puPckt);
		BasePcktUnionTypeDef * 	get(uint8_t ucIndex);
		uint8_t 				get_used_cnt(void);
		uint8_t 				get_capacity(void);
		bool 					is_busy(void);
		void 					clear(void);
};



#endif /* BYZANCE_PROTOCOLBASEPCKTBUFF_H_ */
