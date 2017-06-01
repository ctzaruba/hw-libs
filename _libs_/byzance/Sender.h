/*
 * Sender.h
 *
 *  Created on: 7. 9. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_SENDER_H_
#define BYZANCE_SENDER_H_

#define NEKOMPILUJ_SENDER
#ifdef NEKOMPILUJ_SENDER

#include "SerialPckt.h"
#include "ProtocolDriverBase.h"
#include "ProtocolBase.h"
#include "ProtocolPlus.h"
#include "SenderLite.h"


#include "MqttBuffer.h"
#include "ExtMem.h"
#include "DevList.h"
#include "byzance_debug.h"
#include "MsgIdBuffer.h"
#include "Watchdog.h"




#ifndef SENDER_DEBUGGING
#define SENDER_DEBUGGING_LEVEL						DEBUG_LEVEL_NONE
#endif

#if SENDER_DEBUGGING
	#if SENDER_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define SENDER_LOG(...);					ByzanceLogger::log(__VA_ARGS__);
	#else
		#define SENDER_LOG(...);					{}
	#endif

	#if SENDER_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define SENDER_ERROR(...);					ByzanceLogger::error(__VA_ARGS__);
	#else
		#define SENDER_ERROR(...);					{}
	#endif

	#if SENDER_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define SENDER_WARNING(...);				ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define SENDER_WARNING(...);				{}
	#endif

	#if SENDER_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define SENDER_INFO(...);					ByzanceLogger::info(__VA_ARGS__);
	#else
		#define SENDER_INFO(...);					{}
	#endif

	#if SENDER_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define SENDER_DEBUG(...);					ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define SENDER_DEBUG(...);					{}
	#endif

	#if SENDER_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define SENDER_TRACE(...);					ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define SENDER_TRACE(...);					{}
	#endif

#else
	#define SENDER_LOG(...);						{}
	#define SENDER_ERROR(...);						{}
	#define SENDER_WARNING(...);					{}
	#define SENDER_INFO(...);						{}
	#define SENDER_DEBUG(...);						{}
	#define SENDER_TRACE(...);						{}
#endif




class SerialProtocol;
class WirelessProtocol;
class ProtocolPlus;
class MqttBuffer;
class MessageIdBuffer;
class IntMem;
class ExtMem;
class ByzanceSpi;
class SenderLite;


class Sender{
	public:
		Sender(ExtMem * ext_mem, ByzanceSpi * byz_spi);

		void 					init(void);
		osThreadId 				get_my_thread_id(void);


		//void 					force_enum_with_beacon(bool broadcast, bool brute, int16_t device_index);
		void 					force_enum(bool broadcast, bool brute, int16_t device_index);
		MqttBuffer_Err_TypeDef 	send_msg(message_struct * msg);
		StateEnum_TypeDef 		get_state(void);


#if defined(TARGET_BYZANCE_YODAG2)
		uint8_t 				send_bin(uint32_t binary_len, int16_t short_id, BIN_TYPE binary_type);
		uint32_t 				get_update_status(int16_t * short_id, bool * failed);
		void 					ping_tx_finished(void);
#endif
#if defined(TARGET_BYZANCE_BUSKITG2)

		char * 					print_state(void);
	//	int16_t 				get_my_short_id(void);
		void 					ping_rx_finished(const uint32_t address, const uint8_t index);
#endif



		// MqttBuffer * recieved_buffer(void);
		MqttBuffer_Err_TypeDef get_received_message_buffer_size(uint32_t * par);
		MqttBuffer_Err_TypeDef get_received_message_pick_up(message_struct * msg);

		void attach_byzance_callback_rx_finished(void (*function)(const message_struct * msg));
		void attach_byzance_callback_tx_finished(void (*function)(const message_struct * msg));
		void attach_byzance_callback_overflow(void (*function)(uint8_t));
		void attach_byzance_callback_tx_failed(void (*function)(uint8_t, message_struct *));

        void attach_watchdog(Watchdog * wd);

        MqttBuffer_Err_TypeDef insert_to_rx_buffer(const message_struct * msg);



#if defined(TARGET_BYZANCE_YODAG2)
		void attach_byzance_callback_new_device_found(void (*function)(const char *));
		void attach_dev_list(DevList * dev_list);
#endif
#if defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
		void attach_byzance_callback_connected(void (*function)(int16_t));
		void attach_byzance_callback_binary_transfered(void (*function)(const bool success, const BIN_TYPE bin_type));
#endif

		void attach_int_mem(IntMem * int_mem);

		void sender_callback_tx_finished(const message_struct * msg);
		void sender_callback_rx_finished(const message_struct * msg);
		void sender_callback_overflow(const uint8_t type);
		void sender_callback_tx_failed(const uint8_t * data, const uint16_t data_len, const int16_t dest_short_id);
#if defined(TARGET_BYZANCE_YODAG2)
		void sender_callback_new_device_found(const char* param);
		void sender_bin_callback_tx_end(const bool success, const BIN_TYPE type);
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
		void sender_callback_connection_change(const int16_t param);
		void sender_bin_callback_rx_end(const bool success, const BIN_TYPE type);
#endif

		uint8_t send_beacon(uint8_t index = 0);
		uint8_t send_ping(uint8_t index = 0);


		static uint32_t get_stack_size(void);
		static uint32_t get_free_stack(void);
		static uint32_t get_used_stack(void);
		static uint32_t get_max_stack(void);
		static Thread::State get_thread_state(void);
		static osPriority get_priority(void);

		static Thread                       		* _thread_sender;
		osThreadId 							 		_thread_sender_id;
		Timer										_sender_timer;
		SenderLite									* _sender_lite;

// FIXME protected:
#if defined(TARGET_BYZANCE_YODAG2)
		DigitalIn									* _bus_de;
		DevList										* _p_dev_list;
		MsgIdBuffer									* _msg_id_list;
		Callback<void(const char*)> 				_byzance_callback_new_device_found;
#endif

#if defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
		Callback<void(int16_t)> 					_byzance_callback_connection_change;
		Callback<void(const bool, const BIN_TYPE)> 	_byzance_callback_rx_end;
#endif
/*#if defined(TARGET_BYZANCE_BUSKITG2)
		ProtocolDriverBase							* _driver_rs485;
		ProtocolBase								* _base_rs485;
		ProtocolPlus								* _plus_rs485;
#endif*/


#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_YODAG2)
		//RadioControlStructTypeDef					_radio_man;
#endif
		//PingManagerStructTypeDef					_ping_man;


		//DeviceStateStructTypeDef					_my_id;

// FIXME protected:
protected:
		ItfEnum_TypeDef 							_bin_last_interface;
		bool										_bin_failed;				// byl vyvolan callback se selhanim prenosu binarky.
		int16_t										_bin_short_id;
		MqttBuffer									* _to_send_buffer = NULL;			// Poslat zpravu pres protokol
		MqttBuffer									* _received_buffer = NULL;			// Zprava prijata pres protokol.
        Watchdog                                    * _wd;


		Callback<void(const message_struct *)> 		_byzance_callback_rx_finished;
		Callback<void(const message_struct *)> 		_byzance_callback_tx_finished;
		Callback<void(uint8_t)> 					_byzance_callback_overflow;
		Callback<void(uint8_t, message_struct *)> 	_byzance_callback_tx_failed;



		void 			run(void);



		void			device_manager(void);
		void 			radio_manager(void);
		void 			ping_manager(void);
		MqttBuffer_Err_TypeDef  buffer_processing(void);
		};

#endif

#endif /* BYZANCE_SENDER_H_ */




