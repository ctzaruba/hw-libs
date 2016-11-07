/*
 * Sender.h
 *
 *  Created on: 7. 9. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_SENDER_H_
#define BYZANCE_SENDER_H_

#include "SerialProtocol.h"
#include "WirelessProtocol.h"
#include "ProtocolPlus.h"
#include "MqttBuffer.h"
#include "ExtMem.h"


#define		MQTT_BUFF_ADD_REPEAT	(6)		// Kolikrat se pokusim vlozit predana data do odesilaciho bufferu.
#define		SENDER_TIMEOUT_LIMIT	(8)	// Hranice, nad kterou device prohlasim za mrtvy (metrika neni 1 fail  -. prictu 1,  dle zavaznosti)


class SerialProtocol;
class WirelessProtocol;
template <class W> class ProtocolPlus;
class MqttBuffer;
class MessageIdBuffer;
class IntMem;
class ExtMem;

class Sender{
	public:
		Sender(ExtMem * ext_mem);

		void init(void);
		void run(void);

		void force_enum(void);
		MqttBuffer_Err_TypeDef send_msg(message_struct * msg);

#if defined(TARGET_BYZANCE_YODAG2)
		uint8_t send_bin(uint32_t binary_len, int16_t short_id, BIN_TYPE binary_type);
		void exchange_id_force_start(void);
		uint32_t get_update_status(int16_t * short_id, bool * failed);
#else
		int16_t is_connected(void);
		int16_t get_my_short_id(void);
#endif


		MqttBuffer * recieved_buffer(void);

		void attach_byzance_callback_rx_finished(void (*function)(PureRxDataStructTypeDef *));
		void attach_byzance_callback_tx_finished(void (*function)(void));
		void attach_byzance_callback_rx_long_data(void (*function)(int32_t data_len));
		void attach_byzance_callback_rx_long_part(void (*function)(void));
		void attach_byzance_callback_overflow(void (*function)(uint8_t));
		void attach_byzance_callback_tx_failed(void (*function)(uint8_t, message_struct *));

#if defined(TARGET_BYZANCE_YODAG2)
		void attach_sender_callback_new_device_found(void (*function)(char *)){
			_byzance_callback_new_device_found.attach(function);
		}

		template<typename T>
		void attach_sender_callback_new_device_found(T *object, void (T::*member)(char *)) {
			_byzance_callback_new_device_found.attach(object, member);
		}

		void attach_dev_list(DevList * dev_list){
			_p_dev_list = dev_list;
		}

#else
		void attach_sender_callback_connection_change(void (*function)(int16_t)){
			_byzance_callback_connection_change.attach(function);
		}

		template<typename T>
		void attach_sender_callback_connection_change(T *object, void (T::*member)(int16_t)) {
			_byzance_callback_connection_change.attach(object, member);
		}


		void attach_sender_callback_binary_transfered(void (*function)(uint8_t, uint32_t)){
			_byzance_callback_binary_transfered.attach(function);
		}

		template<typename T>
		void attach_sender_callback_binary_transfered(T *object, void (T::*member)(uint8_t)) {
			_byzance_callback_binary_transfered.attach(object, member);
		}
#endif
		void attach_int_mem(IntMem * int_mem);

		void byzance_callback_rx_finished(PureRxDataStructTypeDef * rx_data);
		void byzance_callback_tx_finished(void);
		void byzance_callback_rx_long_data(int32_t data_len);
		void byzance_callback_rx_long_part(void);
		void byzance_callback_overflow(uint8_t type);
		void byzance_callback_tx_failed(uint8_t type,  bool device_dead, int16_t device_short_id);
#if defined(TARGET_BYZANCE_YODAG2)
		void byzance_callback_new_device_found(char* param);
#else
		void byzance_callback_connection_change(int16_t param);
		void byzance_callback_binary_transfered(uint8_t value, uint32_t size);
#endif

		static uint32_t get_stack_size(void);
		static uint32_t get_free_stack(void);
		static uint32_t get_used_stack(void);
		static uint32_t get_max_stack(void);


protected:
#if defined(TARGET_BYZANCE_YODAG2)
		SerialProtocol								* _base_rs485;
		WirelessProtocol							* _base_nrf;

		ProtocolPlus<SerialProtocol> 				* _plus_rs485;
		//ProtocolPlus<WirelessProtocol> 				* _plus_nrf;

		DigitalIn									* _bus_de;
		DevList										* _p_dev_list;
		MessageIdBuffer								* _msg_id_list;

		Callback<void(char*)> 						_byzance_callback_new_device_found;
#endif

#if defined(TARGET_BYZANCE_BUSKITG2)
		SerialProtocol								* _base_rs485;
		ProtocolPlus<SerialProtocol> 				* _plus_rs485;

		DigitalIn									*_bus_de;

		Callback<void(int16_t)> 					_byzance_callback_connection_change;
		Callback<void(uint8_t, uint32_t size)> 		_byzance_callback_binary_transfered;
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2)
		WirelessProtocol							* _base_nrf;
		ProtocolPlus<WirelessProtocol> 				* _plus_nrf;

		Callback<void(int16_t)> 					_byzance_callback_connection_change;
		Callback<void(uint8_t, uint32_t size)> 		_byzance_callback_binary_transfered;
#endif

		int16_t							_my_short_id;
		ItfEnum_TypeDef 							_last_bin_interface;
		MqttBuffer									* _to_send_buffer;			// Poslat zpravu pres protokol
		MqttBuffer									* _received_buffer;				// Zprava prijata pres protokol.
		static Thread                       		* _thread_sender;

		Callback<void(PureRxDataStructTypeDef *)> 					_byzance_callback_rx_finished;
		Callback<void(void)> 						_byzance_callback_tx_finished;
		Callback<void(int32_t)> 					_byzance_callback_rx_long_data;
		Callback<void(void)> 						_byzance_callback_rx_long_part;
		Callback<void(uint8_t)> 					_byzance_callback_overflow;
		Callback<void(uint8_t, message_struct *)> 	_byzance_callback_tx_failed;



		void buffer_processing(void);
		void add_msg_convertor(uint8_t * data, message_struct * msg);
		void add_msg_helper(message_struct * msg, int16_t device_short_id);

};

#endif /* BYZANCE_SENDER_H_ */




