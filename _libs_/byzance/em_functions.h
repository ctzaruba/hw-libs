/*
 * em_funtions.h
 *
 *  Created on: 14. 3. 2017
 *      Author: Viktor
 */

#ifndef EM_FUNTIONS_H_
#define EM_FUNTIONS_H_

//#include "mbed.h"
//#include "byzance.h"
#include "base64.h"
#include "MqttBuffer.h"
#include "byzance_debug.h"


#ifndef BYZANCE_EM_DEBUGGING_LEVEL
#define BYZANCE_EM_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if BYZANCE_EM_DEBUGGING
	#if BYZANCE_EM_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define BYZANCE_EM_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define BYZANCE_EM_LOG(...);		{}
	#endif

	#if BYZANCE_EM_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define BYZANCE_EM_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define BYZANCE_EM_ERROR(...);		{}
	#endif

	#if BYZANCE_EM_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define BYZANCE_EM_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define BYZANCE_EM_WARNING(...);	{}
	#endif

	#if BYZANCE_EM_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define BYZANCE_EM_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define BYZANCE_EM_INFO(...);	{}
	#endif

	#if BYZANCE_EM_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define BYZANCE_EM_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define BYZANCE_EM_DEBUG(...);		{}
	#endif

	#if BYZANCE_EM_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define BYZANCE_EM_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define BYZANCE_EM_TRACE(...);		{}
	#endif

#else
	#define BYZANCE_EM_LOG(...);		{}
	#define BYZANCE_EM_ERROR(...);		{}
	#define BYZANCE_EM_WARNING(...);	{}
	#define BYZANCE_EM_INFO(...);		{}
	#define BYZANCE_EM_DEBUG(...);		{}
	#define BYZANCE_EM_TRACE(...);		{}
#endif



#define RS485_RX			(0)
#define RS485_TX			(1)

#define MAX_PAYLOAD_SIZE	(256)

#define BYZANCE_ELECTROMETER



void 		em_init(void);
uint8_t 	em_rs485_send(uint8_t * data, uint16_t data_len);

void 		em_prepare_to_rs485(message_struct * msg);

uint8_t		em_send_to_sender(unsigned char * data, uint32_t data_len);
void		em_send_to_sender(void);
void 		em_isr(void);
uint8_t 	em_main_loop(void);

#endif /* EM_FUNTIONS_H_ */




