/*
 * Sender.h
 *
 *  Created on: 7. 9. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_SENDER_H_
#define BYZANCE_SENDER_H_

#include "byzance.h"
#include "SerialProtocol.h"
#include "WirelessProtocol.h"
#include "ProtocolPlus.h"
#include "MqttBuffer.h"


#define		MQTT_BUFF_ADD_REPEAT	(6)	// Kolikrat se pokusim vlozit predana data do odesilaciho bufferu.

class SerialProtocol;
class MqttBuffer;


class Sender{
protected:
#if defined(TARGET_BYZANCE_YODAG2)
	SerialProtocol						* _base_rs485;
	WirelessProtocol					* _base_nrf;

	ProtocolPlus<SerialProtocol> 		* _plus_rs485;
	ProtocolPlus<WirelessProtocol> 		* _plus_nrf;

	DigitalIn							*_bus_de;
	DevList								* _p_dev_list;

	Callback<void(char*)> 				_byzance_callback_new_device_found;
#endif

#if defined(TARGET_BYZANCE_BUSKITG2)
	SerialProtocol						* _base_rs485;
	ProtocolPlus<SerialProtocol> 		* _plus_rs485;

	DigitalIn							*_bus_de;

	Callback<void(int16_t)> 			_byzance_callback_connection_change;
	Callback<void(void)> 				_byzance_callback_binary_transfered;
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2)
	WirelessProtocol					* _base_nrf;
	ProtocolPlus<WirelessProtocol> 		* _plus_nrf;

	Callback<void(int16_t)> 			_byzance_callback_connection_change;
	Callback<void(void)> 				_byzance_callback_binary_transfered;
#endif

	volatile int16_t					_my_short_id;
	MqttBuffer							* _to_send_buffer;		// Poslat zpravu pres protokol
	MqttBuffer							* _received_buffer;				// Zprava prijata pres protokol.
	Thread                             	*_sender_thread;

    Callback<void(void)> 				_byzance_callback_rx_finished;
    Callback<void(void)> 				_byzance_callback_tx_finished;
    Callback<void(void)> 				_byzance_callback_tx_long_data;
    Callback<void(void)> 				_byzance_callback_tx_long_part;
    Callback<void(bool)> 				_byzance_callback_overflow;
    Callback<void(void)> 				_byzance_callback_tx_failed;






public:
	Sender(ExtMem * ext_mem){
		_to_send_buffer = new MqttBuffer();
		_received_buffer = new MqttBuffer();

#if defined(TARGET_BYZANCE_YODAG2)
		_my_short_id = SHORT_ID_YODA;
		_bus_de = new DigitalIn(Y02);	// BUS_DIR a BUS_DE piny jsou spojeny, aby se neovlivnovaly, je jeden v High Z

		_base_rs485 = new SerialProtocol(Y05, Y04, 115200, Y03, (int16_t *)&_my_short_id);	// Y3 = dir yoda + exp. board
		_base_nrf =  new WirelessProtocol(Y17,  Y14, Y16, Y15, Y11, Y19, Y08, Y10, Y12, NC, (int16_t *)&_my_short_id);

		_plus_rs485 = new ProtocolPlus<SerialProtocol>(_base_rs485, ITF_RS485);
		_plus_nrf = new ProtocolPlus<WirelessProtocol>(_base_nrf, ITF_NRF);					// Y3 = dir yoda + exp. board

		_plus_rs485->attach_dev_list(_p_dev_list);
		_plus_nrf->attach_dev_list(_p_dev_list);

		_plus_rs485->attach_ext_mem(ext_mem);
		_plus_nrf->attach_ext_mem(ext_mem);
#endif

#if defined(TARGET_BYZANCE_BUSKITG2)
		_my_short_id = SHORT_ID_DEV_DEF;
		_bus_de = new DigitalIn(PB_7);	// BUS_DIR a BUS_DE piny jsou spojeny, aby se neovlivnovaly, je jeden v High Z
		BYZANCE_UNUSED_ARG(ext_mem);

		_base_rs485 = new SerialProtocol(PA_2, PA_3, 115200, PA_1, (int16_t *)&_my_short_id);	// Pozor, ze BUS_DIR (PA_1) a BUS_DE (PB_7) jsou spojene na buskitu.
		_plus_rs485 = new ProtocolPlus<SerialProtocol>(_base_rs485, ITF_RS485);
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2)
		_my_short_id = SHORT_ID_DEV_DEF;
		BYZANCE_UNUSED_ARG(ext_mem);

		// 16 MHz XTAL / 4 -> 4 MHz clock
		HAL_RCC_MCOConfig(RCC_MCO, RCC_MCOSOURCE_HSE, RCC_MCO_DIV4);  // WRLSKIT HSE
		wait_ms(100);

		_base_nrf =  new WirelessProtocol(PB_15, PB_14, PB_13, PB_12, PA_3, PB_7, PA_2, PC_13, PA_1, NC, (int16_t *)&_my_short_id);	// WRLSKIT
		_plus_nrf = new ProtocolPlus<WirelessProtocol>(_base_nrf, ITF_NRF);					// Y3 = dir yoda + exp. board
#endif



#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_BUSKITG2)
		_plus_rs485->attach_sender_callback_rx_finished(this, &Sender::byzance_callback_rx_finished);
		_plus_rs485->attach_sender_callback_tx_finished(this, &Sender::byzance_callback_tx_finished);
		_plus_rs485->attach_sender_callback_tx_long_data(this, &Sender::byzance_callback_tx_long_data);
		_plus_rs485->attach_sender_callback_tx_long_part(this, &Sender::byzance_callback_tx_long_part);
		_plus_rs485->attach_sender_callback_overflow(this, &Sender::byzance_callback_overflow);
		_plus_rs485->attach_sender_callback_tx_failed(this, &Sender::byzance_callback_tx_failed);
#endif

#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_WRLSKITG2)
		_plus_nrf->attach_sender_callback_rx_finished(this, &Sender::byzance_callback_rx_finished);
		_plus_nrf->attach_sender_callback_tx_finished(this, &Sender::byzance_callback_tx_finished);
		_plus_nrf->attach_sender_callback_tx_long_data(this, &Sender::byzance_callback_tx_long_data);
		_plus_nrf->attach_sender_callback_tx_long_part(this, &Sender::byzance_callback_tx_long_part);
		_plus_nrf->attach_sender_callback_overflow(this, &Sender::byzance_callback_overflow);
		_plus_nrf->attach_sender_callback_tx_failed(this, &Sender::byzance_callback_tx_failed);
#endif


#if defined(TARGET_BYZANCE_YODAG2)
		_plus_rs485->attach_sender_callback_new_device_found(this, &Sender::byzance_callback_new_device_found);
		_plus_nrf->attach_sender_callback_new_device_found(this, &Sender::byzance_callback_new_device_found);
#endif
#if defined(TARGET_BYZANCE_BUSKITG2)
		_plus_rs485->attach_sender_callback_connection_change(this, &Sender::byzance_callback_connection_change);
		_plus_rs485->attach_sender_callback_binary_transfered(this, &Sender::byzance_callback_binary_transfered);
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2)
		_plus_nrf->attach_sender_callback_connection_change(this, &Sender::byzance_callback_connection_change);
		_plus_nrf->attach_sender_callback_binary_transfered(this, &Sender::byzance_callback_binary_transfered);
#endif


	};


	void init(void){
	    _sender_thread = new Thread(osPriorityHigh, 2048);
	    _sender_thread->start(this, &Sender::run);
	}


	/**
	 * State machine cele komunikace. Tato vlakno obslujuje veskerou komunikaci po sbernicich.
	 * Vlakno je volano podle volby cekaci doby Thread::wait(cakaci_doba_v_ms);, po vetsinu casu vlakno spi.
	 * https://developer.mbed.org/questions/4632/Keeping-a-thread-object-alive-without-sp/
	 */
	void run(void){
		while(true){
			// Zpracovavam zpravy v bufferu a postupne predem k odeslani.
			buffer_processing();

			// Vykonavani cinnosti samotneho protokolu.
			#if defined(TARGET_BYZANCE_YODAG2)
				_plus_rs485->state_machine();
				_plus_nrf->state_machine();
			#elif defined(TARGET_BYZANCE_BUSKITG2)
				_plus_rs485->state_machine();
			#elif defined(TARGET_BYZANCE_WRLSKITG2)
				_plus_nrf->state_machine();
			#endif
			Thread::wait(1);

			/*static uint32_t devka = 0;
			if ((devka % 500) == 0){
				SENDER("********************************************\n");
				SENDER("stack size = %d\n", _sender_thread->stack_size());
				SENDER("free stack = %d\n", _sender_thread->free_stack());
				SENDER("used stack = %d\n", _sender_thread->used_stack());
				SENDER("max stack = %d\n", _sender_thread->max_stack());
				SENDER("********************************************\n");
				devka = 0;
			}
			devka++;*/
		}
	}


	/**
	 * Uzivatelska funkce pro odesilani dat pres libovolne rozhrani (RS485/433MHz).
	 * Realne je to pridani do odesilaciho bufferu. Funkce se pri problemech pokusi vlozeni opakovat a pomaha
	 * si aktivnim cekanim. Z bufferu si zpravy pak sami posilaji.
	 *
	 * @param pucData 		Pointer na odesilana data (musi byt v pameti po celou dobu odesilani)
	 */
	MqttBuffer_Err_TypeDef send_msg(message_struct * msg){
		static bool 	ready = true;
		uint8_t			cntr;
		uint32_t		buff_size;

		if(ready){
			ready = false;
			cntr = 0;	// Kdyz pridavani dostupne, mohu si mazat citac.

			while((_to_send_buffer->add_message(*msg) != MQTT_BUFFER_OK) && (cntr < MQTT_BUFF_ADD_REPEAT)){
				cntr++;
				SENDER("[Sender:send_msg] buffer wait (%d/%d)\n", cntr, MQTT_BUFF_ADD_REPEAT);
				Thread::wait(1);
			}
			if(cntr == MQTT_BUFF_ADD_REPEAT){
				SENDER("[Sender:send_msg] msg adding to buffer failed\n");
				return MQTT_BUFFER_ERROR;
			}
			ready = true;
		}

		 _to_send_buffer->size(&buff_size);
		SENDER("[Sender:send_msg] msg added to buffer (%d/%d)\n", buff_size, MQTT_BUFFER_CAPACITY);
		return MQTT_BUFFER_OK;
	}


#if defined(TARGET_BYZANCE_YODAG2)
	uint8_t send_bin(uint32_t binary_len, int16_t short_id){
		ItfEnum_TypeDef		msg_itf;

		msg_itf = _p_dev_list->get_itf(_p_dev_list->get_full_id(short_id));

		SENDER("[Sender:send_bin] short_id=0x%04X, binary_len=%d, msg_itf=%s (%d)\n", short_id, binary_len, msg_itf == ITF_RS485 ? "ITF_RS485" : ( msg_itf == ITF_NRF ? "ITF_NRF" : "ITF_ERR"), msg_itf);
		if(msg_itf == ITF_RS485){
			return _plus_rs485->send_bin(binary_len, short_id);
		}else if(msg_itf == ITF_NRF){
			return _plus_nrf->send_bin(binary_len, short_id);
		}
		return 1;	// Nezdarilo se.
	}
#endif


	void buffer_processing(void){
		static uint32_t			buffer_filled = 0;
		static message_struct 	msg;
		static uint8_t 			result_data[MQTT_MAX_PACKET_SIZE];
		static uint16_t			result_data_len;
		static string 			device_full_id;
		static int16_t 			device_short_id;
		static ItfEnum_TypeDef	msg_itf;

		// Postupne odesilani dat z bufferu.
		if(_to_send_buffer->size(&buffer_filled) == MQTT_BUFFER_OK){
			//SENDER("[Sender:run] filled=%d\n", buffer_filled);

			// Neni co odesilat, koncim.
			if(buffer_filled == 0){
				return;
			}

			// Vyjmu celou zpravu
			_to_send_buffer->get_only_message(&msg);
			SENDER("[Sender:run] msg.topic.len=%d, msg.payload.len=%d\n", msg.topic.size(), msg.payload.size());

			// Zkontroluju topic name
			if( msg.topic.size() == 0){
				_to_send_buffer->pick_up_message(&msg);	// Vymazat zpravu z bufferu
				SENDER("[Sender:run] msg.topic.size() == 0,  msg zahozena\n");
				return;	// Kaslat na to.
			}


			// Podle targetu se rozhodnu, pres jaky interface to mohu posilat a zjistim short id.
#if defined(TARGET_BYZANCE_YODAG2)
			SENDER("[Sender:run] list size %d:\n", _p_dev_list->list_length());
			for(uint8_t i = 0; i < _p_dev_list->list_length(); i++){
				SENDER("[%d] %s   %s (%d)\n", i, _p_dev_list->get_full_id_at_index(i), _p_dev_list->get_itf(_p_dev_list->get_full_id_at_index(i)) == ITF_RS485 ? "ITF_RS485" : ( _p_dev_list->get_itf(_p_dev_list->get_full_id_at_index(i)) == ITF_NRF ? "ITF_NRF" : "ITF_ERR"), _p_dev_list->get_itf(_p_dev_list->get_full_id_at_index(i)));
			}
			SENDER("[Sender:run] topic=%s\n", msg.topic.c_str());

			// Vyctu si ze zpravy Full ID a zjistim podle toho interface (rs485/nrf)
			// Topic je ve tvaru 001200224247430E20363439/nazev_subtopicu, kde full ID je IF koncoveho device
			device_full_id = msg.topic.substr(0, FULL_ID_LENGTH);
			msg_itf = _p_dev_list->get_itf(device_full_id.c_str());

			// Pokud vycteni FULL ID hodilo chybu, je to nejaka vadna zprava a nebo takove device vubec nebylo enumerovano.
			if(msg_itf == ITF_ERR) {
				_to_send_buffer->pick_up_message(&msg);	// Vymazat zpravu z bufferu
				SENDER("[Sender:run] msg_itf == ITF_ERR, msg zahozena\n");
				return;	// Kaslat na to.
			}

			// K validnimu Full ID si najdu Short ID.
			device_short_id = _p_dev_list->get_short_id(device_full_id.c_str());
#endif
#if defined(TARGET_BYZANCE_BUSKITG2)
			msg_itf = ITF_RS485;
			device_short_id = SHORT_ID_YODA;
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2)
			msg_itf = ITF_NRF;
			device_short_id = SHORT_ID_YODA;
#endif

			SENDER("[Sender:run] destination full_id=%s, ITF=%s (%d)\n", device_full_id.c_str(), msg_itf == ITF_RS485 ? "ITF_RS485" : ( msg_itf == ITF_NRF ? "ITF_NRF" : "ITF_ERR"), msg_itf);

			// Prevedu data z msg na pole bytu a jeho delku
			convert_mqtt_to_protocol(result_data, &result_data_len, msg.topic.c_str(), (uint16_t)msg.topic.size(), msg.payload.c_str(), (uint16_t)msg.payload.size());


			switch(msg_itf){
#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_BUSKITG2)
				case ITF_RS485:
					// Necham to odeslat pres RS485.
					if(_plus_rs485->is_ready()){
						SENDER("[Sender:run] RS485 ready -> send\n");
						// Kdyz je volno, odeslu to pres rs485 (fixme mozna dulicitni kontrola)
						if(_plus_rs485->send_data(result_data, result_data_len, device_short_id) == 0){
							_to_send_buffer->pick_up_message(&msg);	// Vymazat z bufferu
						}
					}
					break;
#endif
#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_WRLSKITG2)
				case ITF_NRF:
					// Necham to odeslat pres NRF.
					if(_plus_nrf->is_ready()){
						SENDER("[Sender:run] NRF ready -> send\n");
						// Kdyz je volno, odeslu to pres NRF (fixme mozna dulicitni kontrola)
						if(_plus_nrf->send_data(result_data, result_data_len, device_short_id) == 0){
							_to_send_buffer->pick_up_message(&msg);	// Vymazat z bufferu
						}
					}
					break;
#endif
				default:
					// Zprava, co nepatri ani na jeden ITF se zahodi (takova by vubec existovat nemela).
					_to_send_buffer->pick_up_message(&msg);	// Vymazat z bufferu
					SENDER("[Sender:run] MSG with unknown interface -> delete msg\n");
			}
		}else{
			SENDER("[Sender:run] neco se psoralo....\n");
		}
	}


	void attach_byzance_callback_rx_finished(void (*function)(void)){
		_byzance_callback_rx_finished.attach(function);
	}
	void attach_byzance_callback_tx_finished(void (*function)(void)){
		_byzance_callback_tx_finished.attach(function);
	}
	void attach_byzance_callback_tx_long_data(void (*function)(void)){
		_byzance_callback_tx_long_data.attach(function);
	}
	void attach_byzance_callback_tx_long_part(void (*function)(void)){
		_byzance_callback_tx_long_part.attach(function);
	}
	void attach_byzance_callback_overflow(void (*function)(bool)){
		_byzance_callback_overflow.attach(function);
	}
	void attach_byzance_callback_tx_failed(void (*function)(void)){
		_byzance_callback_tx_failed.attach(function);
	}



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


	void attach_sender_callback_binary_transfered(void (*function)(void)){
		_byzance_callback_binary_transfered.attach(function);
	}

	template<typename T>
	void attach_sender_callback_binary_transfered(T *object, void (T::*member)(void)) {
		_byzance_callback_binary_transfered.attach(object, member);
	}
#endif


	void attach_int_mem(IntMem * int_mem){
		#if defined(TARGET_BYZANCE_BUSKITG2)
			_plus_rs485->attach_int_mem(int_mem);
		#endif
		#if  defined(TARGET_BYZANCE_WRLSKITG2)
			_plus_nrf->attach_int_mem(int_mem);
		#endif
	}



	MqttBuffer * recieved_buffer(void){
		return _received_buffer;
	}


	void add_msg_convertor(uint8_t * data, message_struct * msg){
		static char  			topic_name[MQTT_MAX_TOPIC_SIZE];
		static uint16_t			topic_name_len;
		static char  			payload[MQTT_MAX_PAYLOAD_SIZE];
		static uint16_t			payload_len;


		convert_protocol_to_mqtt(topic_name, &topic_name_len, payload, &payload_len, data, NULL);

		msg->topic.assign(topic_name, topic_name_len);
		msg->payload.assign(payload, payload_len);

		SENDER("[Sender: add_msg_convertor] topic=%s (%dB), payload=%dB\n", msg->topic.c_str(), msg->topic.size(), msg->payload.size());
	}


	void add_msg_helper(message_struct * msg){
		uint8_t					cntr;
		uint32_t				buff_size;

		cntr = 0;	// Kdyz pridavani dostupne, mohu si mazat citac.

		while((_received_buffer->add_message(*msg) != MQTT_BUFFER_OK) && (cntr < MQTT_BUFF_ADD_REPEAT)){
			cntr++;
			SENDER("[Sender:add_msg_helper] buffer wait (%d/%d)\n", cntr, MQTT_BUFF_ADD_REPEAT);
			Thread::wait(1);
		}
		if(cntr == MQTT_BUFF_ADD_REPEAT){
			SENDER("[Sender:add_msg_helper] msg adding to buffer failed\n");
			// Zavolam callback do byzance, nejspis buffer overflow.
			_byzance_callback_overflow.call(false);	// Overflow pochazi z vyssi vrstvy protokolu
		}
		_received_buffer->size(&buff_size);
		SENDER("[Sender:add_msg_helper] msg added to buffer (%d/%d)\n", buff_size, MQTT_BUFFER_CAPACITY);
	}





	void byzance_callback_rx_finished(void){
		static message_struct 	msg;
		static bool 			ready = true;


		if(ready){
#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_BUSKITG2)
			ready = false;
			SENDER("[Sender: byzance_callback_rx_finished] rs485==%d\n", _plus_rs485->get_rx_flag());
			if (_plus_rs485->get_rx_flag()){
				add_msg_convertor(_plus_rs485->get_received_data(), &msg);
				_plus_rs485->clear_received_flag();
				add_msg_helper(&msg);
			}
			ready = true;
#endif

#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_WRLSKITG2)
			ready = false;
			SENDER("[Sender: byzance_callback_rx_finished] nrf==%d\n", _plus_nrf->get_rx_flag());
			if(_plus_nrf->get_rx_flag()){
				add_msg_convertor(_plus_nrf->get_received_data(), &msg);
				_plus_nrf->clear_received_flag();
				add_msg_helper(&msg);
			}
			ready = true;
#endif
		}


		// Zavolam callback do byzance
		_byzance_callback_rx_finished.call();
	}
	void byzance_callback_tx_finished(void){
		_byzance_callback_tx_finished.call();
	}
	void byzance_callback_tx_long_data(void){
		_byzance_callback_tx_long_data.call();
	}
	void byzance_callback_tx_long_part(void){
		_byzance_callback_tx_long_part.call();
	}
	void byzance_callback_overflow(bool low_lvl){
		_byzance_callback_overflow.call(low_lvl);
	}
	void byzance_callback_tx_failed(void){
		_byzance_callback_tx_failed.call();
	}
#if defined(TARGET_BYZANCE_YODAG2)
	void byzance_callback_new_device_found(char* param){
		_byzance_callback_new_device_found.call(param);
	}
#else
	void byzance_callback_connection_change(int16_t param){
		_byzance_callback_connection_change.call(param);
	}

	void byzance_callback_binary_transfered(void){
		_byzance_callback_binary_transfered.call();
	}
#endif



#if defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
	bool is_connected(void){
		return _my_short_id != SHORT_ID_DEV_DEF ? true : false;
	}

	int16_t get_my_short_id(void){
		//SENDER("[Sender:get_my_short_id] 0x%04X\n", _my_short_id);
		return _my_short_id;
	}
#endif

};

#endif /* BYZANCE_SENDER_H_ */




