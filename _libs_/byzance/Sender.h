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

public:
	Sender(void){
		_base_rs485 = new SerialProtocol(Y05, Y04, 115200, Y03, &my_short_id);	// Y3 = dir yoda + exp. board
		_base_nrf =  new WirelessProtocol(Y17,  Y14, Y16, Y15, Y11, Y19, Y08, Y10, Y12, NC, &my_short_id);

		_plus_rs485 = new ProtocolPlus<SerialProtocol>(_base_rs485, (int16_t *)&my_short_id, NULL);
		_plus_nrf = new ProtocolPlus<WirelessProtocol>(_base_nrf, (int16_t *)&my_short_id, NULL);					// Y3 = dir yoda + exp. board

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

};

#endif /* BYZANCE_SENDER_H_ */
