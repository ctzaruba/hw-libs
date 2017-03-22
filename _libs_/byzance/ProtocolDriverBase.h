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

// Typy prenasecnyhc transakci
typedef enum WritableTypeEnum: uint8_t{
	WRITABLE_TYPE_NONE = 0, 		// Nepouziva se kontrola obsazenosti sbernice.
	WRITABLE_TYPE_NOW = 1,			// Driver se koukne na aktualni stva, neresi historii.
	WRITABLE_TYPE_DEF = 2,			// Driver poresi i definovanou historii obsazenosti sbernice.
}WritableTypeEnumTypeDef;



class ProtocolDriverBase{

	protected:


	public:
		ProtocolDriverBase(void){

		}

		// realne spolecne
		virtual void 					attach_working_pckt_buff(ProtocolBasePcktBuff * pckt_buffer_loc);
		virtual int						send_pckt(uint8_t * pcData, uint16_t uiLength, WritableTypeEnumTypeDef check_writeable = WRITABLE_TYPE_DEF);
		virtual void 					clear_working_pckt(void);
		virtual ProtocolTimeout *		get_timeout(void);

		virtual bool					is_ready(void);

		virtual bool					writeable(WritableTypeEnumTypeDef type);
};



#endif /* BYZANCE_PROTOCOLDRIVERBASE_H_ */
