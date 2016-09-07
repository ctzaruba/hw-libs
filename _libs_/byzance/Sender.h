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


class SerialProtocol;


class Sender{
protected:
	SerialProtocol						* _base_rs485;
	WirelessProtocol					* _base_nrf;
	ProtocolPlus<SerialProtocol> 		* _plus_rs485;
	ProtocolPlus<WirelessProtocol> 		* _plus_nrf;

	int16_t								my_short_id;
	DevList								* _p_dev_list;

    Callback<void(void)> 				_byzance_callback_rx_finished;
    Callback<void(void)> 				_byzance_callback_tx_finished;
    Callback<void(void)> 				_byzance_callback_tx_long_data;
    Callback<void(void)> 				_byzance_callback_tx_long_part;
    Callback<void(void)> 				_byzance_callback_overflow;
    Callback<void(void)> 				_byzance_callback_tx_failed;

	Callback<void(char*)> 				_byzance_callback_new_device_found;
	Callback<void(int16_t)> 			_byzance_callback_connection_change;



public:
	Sender(ExtMem * _ext_memory){
		_p_dev_list = new DevList(_ext_memory);

		_base_rs485 = new SerialProtocol(Y05, Y04, 115200, Y03, &my_short_id);	// Y3 = dir yoda + exp. board
		_base_nrf =  new WirelessProtocol(Y17,  Y14, Y16, Y15, Y11, Y19, Y08, Y10, Y12, NC, &my_short_id);

		_plus_rs485 = new ProtocolPlus<SerialProtocol>(_base_rs485, _p_dev_list, &my_short_id, _ext_memory);
		_plus_nrf = new ProtocolPlus<WirelessProtocol>(_base_nrf, _p_dev_list, &my_short_id, _ext_memory);					// Y3 = dir yoda + exp. board


		_plus_rs485->attach_sender_callback_rx_finished(this, &Sender::byzance_callback_rx_finished);


#if defined(TARGET_BYZANCE_YODAG2)
		_plus_rs485->attach_sender_callback_new_device_found(this, &Sender::byzance_callback_new_device_found);
		_plus_nrf->attach_sender_callback_new_device_found(this, &Sender::byzance_callback_new_device_found);
#else
		_plus_rs485->attach_sender_callback_connection_change(this, &Sender::byzance_callback_connection_change);
		_plus_nrf->attach_sender_callback_connection_change(this, &Sender::byzance_callback_connection_change);
#endif

	};



	/**
	 * State machine cele komunikace. Tato vlakno obslujuje veskerou komunikaci po sbernicich.
	 * Vlakno je volano podle volby cekaci doby Thread::wait(cakaci_doba_v_ms);, po vetsinu casu vlakno spi.
	 * https://developer.mbed.org/questions/4632/Keeping-a-thread-object-alive-without-sp/
	 */
	void run(){
		while(true){
			#if defined(TARGET_BYZANCE_YODAG2)
				// Postupne odesilani dat z bufferu.
				/*if(_protocol_mqtt_buffer->size()){
					bool ready_rs485 = true;

					if(ready_rs485){


					}
				}*/

				// Vykonavani cinnosti samotneho protokolu.
				_plus_rs485->state_machine();
				_plus_nrf->state_machine();
			#elif defined(TARGET_BYZANCE_BUSKITG2)
				_p_bus_rs485->StateMachine();
			#elif defined(TARGET_BYZANCE_WRLSKITG2)
				_p_bus_wrls->StateMachine();
			#endif
			Thread::wait(100);
		}
	}



	/**
	 * Uzivatelska funkce pro odesilani dat pres libovolne rozhrani (RS485/433MHz).
	 * TODO: implementovat rozhodovani, kam ktera data podle short ID posilat.
	 *
	 * @param pucData 		Pointer na odesilana data (musi byt v pameti po celou dobu odesilani)
	 * @param ulLength 		Delka odesilanych dat.
	 * @param usShortID 	Adresa, kam maji byt data dorucena.
	 */
	void send_data(uint8_t * pucData, uint32_t ulLength, uint16_t usShortID){
		SENDER("[Sender: send_data] len=%dB, dest_short_id=0x%04X\n", ulLength, usShortID);

		#if defined(TARGET_BYZANCE_YODAG2)
			_plus_rs485->send_data(pucData, ulLength, usShortID);
			_plus_nrf->send_data(pucData, ulLength, usShortID);
		#elif defined(TARGET_BYZANCE_BUSKITG2)
			_p_bus_rs485->SendData(pucData, ulLength, usShortID);
		#elif defined(TARGET_BYZANCE_WRLSKITG2)
			_p_bus_wrls->SendData(pucData, ulLength, usShortID);
		#endif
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
	void attach_byzance_callback_overflow(void (*function)(void)){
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
#else
	void attach_sender_callback_connection_change(void (*function)(char *)){
		_byzance_callback_connection_change.attach(function);
	}

	template<typename T>
	void attach_sender_callback_connection_change(T *object, void (T::*member)(char *)) {
		_byzance_callback_connection_change.attach(object, member);
	}
#endif




	void byzance_callback_rx_finished(void){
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
	void byzance_callback_overflow(void){
		_byzance_callback_overflow.call();
	}
	void byzance_callback_tx_failed(void){
		_byzance_callback_tx_failed.call();
	}
#if defined(TARGET_BYZANCE_YODAG2)
	void byzance_callback_new_device_found(char* param){
		_byzance_callback_new_device_found.call(param);
	}
#else
	void byzance_callback_connection_change(char* param){
		_byzance_callback_connection_change.call(param);
	}
#endif



};

#endif /* BYZANCE_SENDER_H_ */




