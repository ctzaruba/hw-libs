/*
 * ProtocolDriverBase.h
 *
 *  Created on: 9. 3. 2017
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLDRIVERBASE_H
#define BYZANCE_PROTOCOLDRIVERBASE_H

class ProtocolBase;

class ProtocolDriverBase{

	protected:


	public:
		ProtocolDriverBase(void){

		}

		~ProtocolDriverBase(void){

		}

		/*
		 * SEND/RECEIVE
		 */
		// todo: prejmenovat, protoze se to menuje send_packet, ale posilatm tam vseobecne data
		virtual int						send_pckt(uint8_t *data, uint16_t len, uint32_t timeout);

		// todo: parametrama bude pointer na data a delku, kterou bych chtel idealne precist
		// navratova hodnota je skutecna delka prectenych dat, nebo zaporny chybovy kod
		virtual int						rcvd_packet(uint8_t *data, uint16_t len);

		// low level driver check
		virtual bool					is_ready(void);

		// checknu, jestli je driver schopny zapisovat
		virtual bool					writeable(uint32_t timeout_us);

		/*
		 * Attach data ready callback
		 */
		virtual void 					attach_data_ready(void (*function)(void));
		virtual void 					attach_data_ready(ProtocolBase *object, void (ProtocolBase::*member)(void));

		/*
		 * Attach data error callback
		 */
		virtual void 					attach_data_error(void (*function)(int));
		virtual void 					attach_data_error(ProtocolBase *object, void (ProtocolBase::*member)(int));
};



#endif /* BYZANCE_PROTOCOLDRIVERBASE_H */
