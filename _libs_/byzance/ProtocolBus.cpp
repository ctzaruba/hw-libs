/*
 * ProtocolBus.cpp
 *
 *  Created on: 5. 9. 2016
 *      Author: Viktor
 */
#ifdef OBSOLETE_BUS

#include "ProtocolBus.h"
/*
#if defined(TARGET_BYZANCE_YODAG2)
	SerialProtocol 			*_p_bus_rs485;
	WirelessProtocol		*_p_bus_wrls;

	DevList					*_p_dev_list;

	int16_t 				_s_my_short_id;
	DigitalIn				*_bus_de;
#elif defined(TARGET_BYZANCE_BUSKITG2)
	SerialProtocol 			*_p_bus_rs485;

	int16_t 				_s_my_short_id = SHORT_ID_DEV_DEF;
	DigitalIn				*_bus_de;
#elif defined(TARGET_BYZANCE_WRLSKITG2)
	WirelessProtocol		*_p_bus_wrls;

	int16_t 				_s_my_short_id = SHORT_ID_DEV_DEF;
#endif
*/


ProtocolBus::ProtocolBus(ExtMem ** _extmem){
	#if defined(TARGET_BYZANCE_YODAG2)
		_p_dev_list = new DevList(*_extmem);
		_bus_de = new DigitalIn(Y02);	// BUS_DIR a BUS_DE piny jsou spojeny, aby se neovlivnovaly, je jeden v High Z

		_s_my_short_id = SHORT_ID_YODA;
		_p_bus_rs485 = new SerialProtocol(Y05, Y04, 115200, Y03, &_s_my_short_id);	// Y3 = dir yoda + exp. board
		_p_bus_rs485->AttachDevList(_p_dev_list);
		_p_bus_rs485->AttachExtMem(_extmem);

		_p_bus_wrls = new WirelessProtocol(Y17,  Y14, Y16, Y15, Y11, Y19, Y08, Y10, Y12, NC, &_s_my_short_id);					// Y3 = dir yoda + exp. board
		_p_bus_wrls->AttachDevList(_p_dev_list);
		_p_bus_wrls->AttachExtMem(_extmem);

		_protocol_mqtt_buffer = new MqttBuffer();


	#elif defined(TARGET_BYZANCE_BUSKITG2)
		_bus_de = new DigitalIn(PB_7);	// BUS_DIR a BUS_DE piny jsou spojeny, aby se neovlivnovaly, je jeden v High Z
		_s_my_short_id = SHORT_ID_DEV_DEF;

		_p_bus_rs485 = new SerialProtocol(PA_2, PA_3, 115200, PA_1, &_s_my_short_id);	// Pozor, ze BUS_DIR (PA_1) a BUS_DE (PB_7) jsou spojene na buskitu.
		BYZANCE_UNUSED_ARG(_extmem);
	#elif defined(TARGET_BYZANCE_WRLSKITG2)
		_s_my_short_id = SHORT_ID_DEV_DEF;

		// 16 MHz XTAL / 4 -> 4 MHz clock
		HAL_RCC_MCOConfig(RCC_MCO, RCC_MCOSOURCE_HSE, RCC_MCO_DIV4);  // WRLSKIT HSE
		wait_ms(100);

		//NRF905       (mosi,  miso,  sck,   csn,   ce,   pwr,  txe,  dr,    am = NC, cd = NC);
		_p_bus_wrls = new WirelessProtocol(PB_15, PB_14, PB_13, PB_12, PA_3, PB_7, PA_2, PC_13, PA_1, NC, &_s_my_short_id); // WRLSKIT
		BYZANCE_UNUSED_ARG(_extmem);
	#endif
}



/**
 * State machine cele komunikace. Tato vlakno obslujuje veskerou komunikaci po sbernicich.
 * Vlakno je volano podle volby cekaci doby Thread::wait(cakaci_doba_v_ms);, po vetsinu casu vlakno spi.
 * https://developer.mbed.org/questions/4632/Keeping-a-thread-object-alive-without-sp/
 */
void ProtocolBus::run(){
	while(true){
		#if defined(TARGET_BYZANCE_YODAG2)
			// Postupne odesilani dat z bufferu.
			/*if(_protocol_mqtt_buffer->size()){
				bool ready_rs485 = true;

				if(ready_rs485){


				}
			}*/

			// Vykonavani cinnosti samotneho protokolu.
			_p_bus_rs485->StateMachine();
			_p_bus_wrls->StateMachine();
		#elif defined(TARGET_BYZANCE_BUSKITG2)
			_p_bus_rs485->StateMachine();
		#elif defined(TARGET_BYZANCE_WRLSKITG2)
			_p_bus_wrls->StateMachine();
		#endif
		Thread::wait(1);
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
void ProtocolBus::send_data(uint8_t * pucData, uint32_t ulLength, uint16_t usShortID){
	#if defined(TARGET_BYZANCE_YODAG2)
		_p_bus_rs485->SendData(pucData, ulLength, usShortID);
		_p_bus_wrls->SendData(pucData, ulLength, usShortID);
	#elif defined(TARGET_BYZANCE_BUSKITG2)
		_p_bus_rs485->SendData(pucData, ulLength, usShortID);
	#elif defined(TARGET_BYZANCE_WRLSKITG2)
		_p_bus_wrls->SendData(pucData, ulLength, usShortID);
	#endif
}


/**
 * Uzivatelska funkce pro odesilani dat pres libovolne rozhrani (RS485/433MHz).
 * Data jsem pred odesilanim bufferovana.
 */
void ProtocolBus::send_data(message_struct * msg){
	_protocol_mqtt_buffer->add_message(*msg);
}


	/**
	 * Zajisti odeslani binarky ulozene v externi FLASH pameti Yody do device.
	 * Staci zavolat a fce se o cele postara.
	 *
	 * @param uiLength		Delka binarky v Bytech.
	 * @param usShortID		Short ID device kam ma byt binarka dorucena.
	 */
#if defined(TARGET_BYZANCE_YODAG2)
	void ProtocolBus::send_bin(uint32_t uiLength, uint16_t usShortID){
    	_p_bus_rs485->send_bin(uiLength, usShortID);
    	_p_bus_wrls->send_bin(uiLength, usShortID);
    }


    /**
     * Verejny pristup k device listu.
     */
	DevList * ProtocolBus::get_dev_list(void){
    	return _p_dev_list;
    }
#endif


	/**
	* Funkce pro zjisteni aktualniho stavu pripojeni device k Yodovi.
	*
	* @return true - pripojeno k Yodovi (tj. device ma priraze Short ID), jinak false
	*/
#if defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
	bool ProtocolBus::is_connected(void){
		if(_s_my_short_id != SHORT_ID_DEV_DEF){
			return true;
		}else{
			return false;
		}
	}
#endif



/**
 * Getter na pointer s prijatymi daty.
 */
uint8_t * ProtocolBus::get_rx_data(void){
	#if defined(TARGET_BYZANCE_YODAG2)
		if(_p_bus_rs485->_protocol->get_rx_flag() != 0){
			return _p_bus_rs485->_protocol->get_rx_data();
		}else{
			return _p_bus_wrls->_protocol->get_rx_data();
		}
	#elif defined(TARGET_BYZANCE_BUSKITG2)
		return _p_bus_rs485->_protocol->get_rx_data();
	#elif defined(TARGET_BYZANCE_WRLSKITG2)
		return _p_bus_wrls->_protocol->get_rx_data();
	#endif
}



/**
 * Getter na delku prijatych dat.
 */
uint32_t ProtocolBus::get_rx_data_len(void){
	#if defined(TARGET_BYZANCE_YODAG2)
		if(_p_bus_rs485->_protocol->get_rx_flag() != 0){
			return _p_bus_rs485->_protocol->get_rx_data_len();
		}else{
			return _p_bus_wrls->_protocol->get_rx_data_len();
		}
	#elif defined(TARGET_BYZANCE_BUSKITG2)
		return _p_bus_rs485->_protocol->get_rx_data_len();
	#elif defined(TARGET_BYZANCE_WRLSKITG2)
		return _p_bus_wrls->_protocol->get_rx_data_len();
	#endif
}


/**
 * Getter na Flag rikajici, ze jsou pripravena data k vyzvednuti.
 */
uint8_t ProtocolBus::get_rx_flag(void){
	#if defined(TARGET_BYZANCE_YODAG2)
		if(_p_bus_rs485->_protocol->get_rx_flag() != 0){
			return _p_bus_rs485->_protocol->get_rx_flag();
		}else{
			return _p_bus_wrls->_protocol->get_rx_flag();
		}
	#elif defined(TARGET_BYZANCE_BUSKITG2)
		return _p_bus_rs485->_protocol->get_rx_flag();
	#elif defined(TARGET_BYZANCE_WRLSKITG2)
		return _p_bus_wrls->_protocol->get_rx_flag();
	#endif
}

/**
 * Vymazaze flag indikujici nove prijata data. Teprve po smazani protokol pripravi dalsi data k vyzvednuti.
 */
void ProtocolBus::clear_rx_flag(void){
	#if defined(TARGET_BYZANCE_YODAG2)
		if(_p_bus_rs485->_protocol->get_rx_flag() != 0){
			_p_bus_rs485->_protocol->clear_rx_flag();
		}else{
			_p_bus_wrls->_protocol->clear_rx_flag();
		}
	#elif defined(TARGET_BYZANCE_BUSKITG2)
		_p_bus_rs485->_protocol->clear_rx_flag();
	#elif defined(TARGET_BYZANCE_WRLSKITG2)
		_p_bus_wrls->_protocol->clear_rx_flag();
	#endif
}




/**
 * Vraci Short ID zarizeni, od ktereho jsou prijata posledni data. Tzn. je to Short ID odesialtele posledni dorucene zpravy.
 */
uint16_t ProtocolBus::get_src_short_id(void){
	#if defined(TARGET_BYZANCE_YODAG2)
		if(_p_bus_rs485->_protocol->get_rx_flag() != 0){
			return _p_bus_rs485->_protocol->get_src_id();
		}else{
			return _p_bus_wrls->_protocol->get_src_id();
		}
	#elif defined(TARGET_BYZANCE_BUSKITG2)
		return _p_bus_rs485->_protocol->get_src_id();
	#elif defined(TARGET_BYZANCE_WRLSKITG2)
		return _p_bus_wrls->_protocol->get_src_id();
	#endif
}


/**
 * Vraci short ID daneho zarizeni.
 * Pokud dany Device nema jeste prirazeno Short ID, vraci se vychozi vychozi hodnota pro Device.
 * Yoda ma take svuj Short ID, je vsak pevne definovany (ProtocolDefinitions.h).
 *
 * Stav pripojeni Device lze zjistit fci is_connected().
 */
uint16_t ProtocolBus::get_my_short_id(void){
	return _s_my_short_id;
}



/**
 * Funkce pro navazani uzivatelskeho callbacku.
 * Callback je zavolan po uspesnem dokonceni prijmu dat po sbernici.
 */
void ProtocolBus::attach_rx_finished(void (*pfCb)(void)){
	#if defined(TARGET_BYZANCE_YODAG2)
		_p_bus_rs485->AttachRxFinished(pfCb);
		_p_bus_wrls->AttachRxFinished(pfCb);
	#elif defined(TARGET_BYZANCE_BUSKITG2)
		_p_bus_rs485->AttachRxFinished(pfCb);
	#elif defined(TARGET_BYZANCE_WRLSKITG2)
		_p_bus_wrls->AttachRxFinished(pfCb);
	#endif
}


/**
 * Funkce pro navazani uzivatelskeho callbacku.
 * Callback je zavolan po uspesnem dokonceni odesilani dat po sbernici.
 */
void ProtocolBus::attach_tx_finished(void (*pfCb)(void)){
	#if defined(TARGET_BYZANCE_YODAG2)
		_p_bus_rs485->AttachTxFinished(pfCb);
		_p_bus_wrls->AttachTxFinished(pfCb);
	#elif defined(TARGET_BYZANCE_BUSKITG2)
		_p_bus_rs485->AttachTxFinished(pfCb);
	#elif defined(TARGET_BYZANCE_WRLSKITG2)
		_p_bus_wrls->AttachTxFinished(pfCb);
	#endif
}


/**
 * Funkce pro navazani uzivatelskeho callbacku.
 * Callback je zavolan po prijeti prvniho packetu po sbernici a zjisteni,
 * ze se data nevejdou do bufferu. Pote jsou data uzivateli predavana postupne a
 * kazda cast dat je vyzvednutelna funkci navazanou v callbacku attach_rx_long_data_part.
 */
void ProtocolBus::attach_rx_long_data(void (*pfCb)(void)){
	#if defined(TARGET_BYZANCE_YODAG2)
		_p_bus_rs485->AttachRxLongData(pfCb);
		_p_bus_wrls->AttachRxLongData(pfCb);
	#elif defined(TARGET_BYZANCE_BUSKITG2)
		_p_bus_rs485->AttachRxLongData(pfCb);
	#elif defined(TARGET_BYZANCE_WRLSKITG2)
		_p_bus_wrls->AttachRxLongData(pfCb);
	#endif
}


/**
 * Funkce pro navazani uzivatelskeho callbacku.
 * Callback je zavolan pri prijmu casti dlouhych dat (viz attach_rx_long_data)
 */
void ProtocolBus::attach_rx_long_data_part(void (*pfCb)(void)){
	#if defined(TARGET_BYZANCE_YODAG2)
		_p_bus_rs485->AttachRxLongPart(pfCb);
		_p_bus_wrls->AttachRxLongPart(pfCb);
	#elif defined(TARGET_BYZANCE_BUSKITG2)
		_p_bus_rs485->AttachRxLongPart(pfCb);
	#elif defined(TARGET_BYZANCE_WRLSKITG2)
		_p_bus_wrls->AttachRxLongPart(pfCb);
	#endif
}



/**
 * Funkce pro navazani uzivatelskeho callbacku.
 * Callback je zavolan kdyz dojde k prepsani nevyzvednutych dat novymi daty.
 */
void ProtocolBus::attach_overflow(void (*pfCb)(void)){
	#if defined(TARGET_BYZANCE_YODAG2)
		_p_bus_rs485->AttachOverFlow(pfCb);
		_p_bus_wrls->AttachOverFlow(pfCb);
	#elif defined(TARGET_BYZANCE_BUSKITG2)
		_p_bus_rs485->AttachOverFlow(pfCb);
	#elif defined(TARGET_BYZANCE_WRLSKITG2)
		_p_bus_wrls->AttachOverFlow(pfCb);
	#endif
}


/**
 * Funkce pro navazani uzivatelskeho callbacku.
 * Callback je zavolan po opakovane neuspesnem odeslani dat.
 */
void ProtocolBus::attach_tx_failed(void (*pfCb)(void)){
	#if defined(TARGET_BYZANCE_YODAG2)
		_p_bus_rs485->AttachTxFailed(pfCb);
		_p_bus_wrls->AttachTxFailed(pfCb);
	#elif defined(TARGET_BYZANCE_BUSKITG2)
		_p_bus_rs485->AttachTxFailed(pfCb);
	#elif defined(TARGET_BYZANCE_WRLSKITG2)
		_p_bus_wrls->AttachTxFailed(pfCb);
	#endif
}


/**
 * Funkce pro navazani uzivatelskeho callbacku.
 * Callback je zavolan, kdyz v Yodovi uspesne skonci enumerace a je pridano nove zarizeni,
 */
#if defined(TARGET_BYZANCE_YODAG2)
void ProtocolBus::attach_new_device_found(void (*pfCb)(char *)){
	_p_bus_rs485->AttachNewDevFound(pfCb);
	_p_bus_wrls->AttachNewDevFound(pfCb);
}

/**
 * Funkce pro navazani uzivatelskeho callbacku.
 * Callback je zavolan, kdyz v Device uspesne skonci enumerace. Do budoucna bude informovat i o odpojeni Device.
 */
#elif defined(TARGET_BYZANCE_BUSKITG2)
void ProtocolBus::attach_connection_change(void (*pfCb)(int16_t)){
	_p_bus_rs485->AttachConnectionChange(pfCb);
}
#elif defined(TARGET_BYZANCE_WRLSKITG2)
void ProtocolBus::attach_connection_change(void (*pfCb)(int16_t)){
	_p_bus_wrls->AttachConnectionChange(pfCb);
}
#endif

#endif


