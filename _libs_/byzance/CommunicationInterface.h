/*
 * CommunicationInterface.h
 *
 *  Created on: 28. 6. 2016
 *      Author: Viktor
 */

#ifdef PRESUNUTO_DO_PROTOCOL_BUS


#ifndef COMMUNICATIONINTERFACE_H_
#define COMMUNICATIONINTERFACE_H_

#include "byzance.h"


#if defined(TARGET_BYZANCE_YODAG2)
	void BusRs485_CallbackRxFinished(void);
	void BusRs485_CallbackTxFinished(void);
	void BusRs485_CallbackRxLongData(void);
	void BusRs485_CallbackRxLongPart(void);
	void BusRs485_CallbackOverFlow(void);
	void BusRs485_CallbackTxFailed(void);

	void BusWrls_CallbackRxFinished(void);
	void BusWrls_CallbackTxFinished(void);
	void BusWrls_CallbackRxLongData(void);
	void BusWrls_CallbackRxLongPart(void);
	void BusWrls_CallbackOverFlow(void);
	void BusWrls_CallbackTxFailed(void);

	void pokusny_callback(char *);

#elif defined(TARGET_BYZANCE_BUSKITG2)
	void BusRs485_CallbackRxFinished(void);
	void BusRs485_CallbackTxFinished(void);
	void BusRs485_CallbackRxLongData(void);
	void BusRs485_CallbackRxLongPart(void);
	void BusRs485_CallbackOverFlow(void);
	void BusRs485_CallbackTxFailed(void);

#elif defined(TARGET_BYZANCE_WRLSKITG2)
	void BusWrls_CallbackRxFinished(void);
	void BusWrls_CallbackTxFinished(void);
	void BusWrls_CallbackRxLongData(void);
	void BusWrls_CallbackRxLongPart(void);
	void BusWrls_CallbackOverFlow(void);
	void BusWrls_CallbackTxFailed(void);
#else
	#error "Unknown target."
#endif



#endif /* COMMUNICATIONINTERFACE_H_ */

#endif
