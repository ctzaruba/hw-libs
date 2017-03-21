/*
 * ProtocolDriverBase.h
 *
 *  Created on: 9. 3. 2017
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLDRIVERBASE_H_
#define BYZANCE_PROTOCOLDRIVERBASE_H_

#include "ByzanceCore.h"
#include "byzance_debug.h"




class ProtocolDriverBase{

	protected:


	public:
		ProtocolDriverBase(void){

		}

		// realne spolecne
		virtual void 					attach_working_pckt_buff(ProtocolBasePcktBuff * pckt_buffer_loc);
		virtual int						send_pckt(uint8_t * pcData, uint16_t uiLength, bool check_writeable = true);
		virtual void 					clear_working_pckt(void);
		virtual ProtocolTimeout *		get_timeout(void);

		virtual bool					is_ready(void);

		virtual bool					writeable(void);
};



#endif /* BYZANCE_PROTOCOLDRIVERBASE_H_ */
