#if BYZANCE_SUPPORTS_PROTOCOL

#include "Sender.h"
#include "MsgIdBuffer.h"
#include "ByzanceLogger.h"

Thread *Sender::_thread_sender;


Sender::Sender(ExtMem * ext_mem, ByzanceSpi * byz_spi){
	_to_send_buffer = new MqttBuffer();		// Inicializace bufferu na data odesilana Senderem pryc.
	_received_buffer = new MqttBuffer();	// Inicializace bufferu na prijimana data.
	_sender_timer.start();					// Pustim si Timer pro tuto vrstvu.


#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
	_my_id.my_short_id = SHORT_ID_YODA;
	// old _my_id.radio_address = RADIO_NRF_ADDRESS_SERVICE;
	_bin_last_interface = ITF_UNKNOWN;
	_bus_de = new DigitalIn(Y02);			// BUS_DIR a BUS_DE piny jsou spojeny, aby se neovlivnovaly, je jeden v High Z


	// YODA inicializace
	_base_rs485 = new SerialProtocol(Y05, Y04, 115200, Y03, &_my_id);	// Y3 = dir yoda + exp. board
	_plus_rs485 = new ProtocolPlus<SerialProtocol>(_base_rs485, ITF_RS485);

	// CSN - Y15, CE  - Y11, PWR - Y19, TXE - Y08, DR  - Y10, AM  - NC, CD  - NC
	_base_nrf =  new WirelessProtocol(byz_spi, Y15, Y11, Y19, Y08, Y10, NC, NC, &_my_id);
	_plus_nrf = new ProtocolPlus<WirelessProtocol>(_base_nrf, ITF_NRF);

	_base_nrf->attach_dr_callback(this, &Sender::data_rx_finished);	// Callback nahoru, thread safe obluha ISR prijmu z NRF pres SPI
	//_base_nrf->get_pckt()->_nrf905->config_SetRxAddress(RADIO_NRF_ADDRESS_SERVICE);
	//_base_nrf->get_base()->set_my_radio_address(RADIO_NRF_ADDRESS_SERVICE);
	_base_nrf->get_pckt()->set_nrf_rx_address(RADIO_NRF_ADDRESS_SERVICE);
	_base_nrf->get_pckt()->set_nrf_tx_address(RADIO_NRF_ADDRESS_SERVICE);


	_msg_id_list = new MsgIdBuffer();		// Konstrukc eobjektu pro kontrolu vyresenych MessageId v JSONech.

	_plus_rs485->attach_ext_mem(ext_mem);
	_plus_nrf->attach_ext_mem(ext_mem);

	_dev_man.state = DEV_MAN_POWER_UP;
	_radio_man.state = RADIO_MAN_POWER_UP;
	_dev_man.sub_state = DEV_MAN_SUB_DISABLE;
	_dev_man.sub_state_cntr = 0;
	_dev_man.state_backup = DEV_MAN_POWER_UP;
#endif



#if defined(TARGET_BYZANCE_BUSKITG2)
	_my_id.my_short_id = SHORT_ID_DEV_DEF;
	_my_id.state = DEV_STATE_UNKNOWN;
	_my_id.yoda_hash = 0;
	_bus_de = new DigitalIn(PB_7);	// BUS_DIR a BUS_DE piny jsou spojeny, aby se neovlivnovaly, je jeden v High Z
	BYZANCE_UNUSED_ARG(ext_mem);

    // DEVICE inicializace
    _base_rs485 = new SerialProtocol(PA_2, PA_3, 115200, PA_1, &_my_id);	// Pozor, ze BUS_DIR (PA_1) a BUS_DE (PB_7) jsou spojene na buskitu.
    _plus_rs485 = new ProtocolPlus<SerialProtocol>(_base_rs485, ITF_RS485);
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2)
	_my_id.my_short_id = SHORT_ID_DEV_DEF;
	//_my_id.radio_address = RADIO_NRF_ADDRESS_SERVICE;
	_my_id.state = DEV_STATE_UNKNOWN;
	_my_id.yoda_hash = 0;
	BYZANCE_UNUSED_ARG(ext_mem);

	// 16 MHz XTAL / 4 -> 4 MHz clock
	HAL_RCC_MCOConfig(RCC_MCO, RCC_MCOSOURCE_HSE, RCC_MCO_DIV4);  // WRLSKIT HSE
	wait_ms(100);

	_base_nrf =  new WirelessProtocol(byz_spi, PB_12, PA_3, PB_7, PA_2, PC_13, NC, NC, &_my_id);	// WRLSKIT - PA_1
	_plus_nrf = new ProtocolPlus<WirelessProtocol>(_base_nrf, ITF_NRF);					// Y3 = dir yoda + exp. board
	_base_nrf->attach_dr_callback(this, &Sender::data_rx_finished);						// Callback nahoru, thread safe obluha ISR prijmu z NRF pres SPI
	//_base_nrf->get_pckt()->_nrf905->config_SetRxAddress(RADIO_NRF_ADDRESS_SERVICE);
	_base_nrf->get_pckt()->set_nrf_rx_address(RADIO_NRF_ADDRESS_SERVICE);
	_base_nrf->get_pckt()->set_nrf_tx_address(RADIO_NRF_ADDRESS_SERVICE);
#endif



#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E) || \
	defined(TARGET_BYZANCE_BUSKITG2)
	_plus_rs485->attach_sender_callback_rx_finished(this, &Sender::sender_callback_rx_finished);
	_plus_rs485->attach_sender_callback_tx_finished(this, &Sender::sender_callback_tx_finished);
	_plus_rs485->attach_sender_callback_overflow(this, &Sender::sender_callback_overflow);
	_plus_rs485->attach_sender_callback_tx_failed(this, &Sender::sender_callback_tx_failed);
#endif

#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E) || \
	defined(TARGET_BYZANCE_WRLSKITG2)
	_plus_nrf->attach_sender_callback_rx_finished(this, &Sender::sender_callback_rx_finished);
	_plus_nrf->attach_sender_callback_tx_finished(this, &Sender::sender_callback_tx_finished);
	_plus_nrf->attach_sender_callback_overflow(this, &Sender::sender_callback_overflow);
	_plus_nrf->attach_sender_callback_tx_failed(this, &Sender::sender_callback_tx_failed);
#endif

#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
	_plus_rs485->attach_sender_callback_new_device_found(this, &Sender::sender_callback_new_device_found);
	_plus_rs485->attach_sender_callback_bin_failed(this, &Sender::sender_callback_bin_failed);
	_plus_rs485->attach_sender_callback_enum_tx_failed(this, &Sender::enum_tx_failed);
	_plus_rs485->attach_sender_callback_ping_tx_finished(this, &Sender::ping_tx_finished);

	_plus_nrf->attach_sender_callback_new_device_found(this, &Sender::sender_callback_new_device_found);
	_plus_nrf->attach_sender_callback_bin_failed(this, &Sender::sender_callback_bin_failed);
	_plus_nrf->attach_sender_callback_beacon_tx_finished(this, &Sender::beacon_tx_finished);
	_plus_nrf->attach_sender_callback_beacon_tx_failed(this, &Sender::beacon_tx_failed);
	_plus_nrf->attach_sender_callback_enum_tx_failed(this, &Sender::enum_tx_failed);
	_plus_nrf->attach_sender_callback_ping_tx_finished(this, &Sender::ping_tx_finished);
#endif
#if defined(TARGET_BYZANCE_BUSKITG2)
	_plus_rs485->attach_sender_callback_connection_change(this, &Sender::sender_callback_connection_change);
 	_plus_rs485->attach_sender_callback_binary_transfered(this, &Sender::sender_callback_binary_transfered);
 	_plus_rs485->attach_sender_callback_ping_rx_finished(this, &Sender::ping_rx_finished);
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2)
	_plus_nrf->attach_sender_callback_connection_change(this, &Sender::sender_callback_connection_change);
	_plus_nrf->attach_sender_callback_binary_transfered(this, &Sender::sender_callback_binary_transfered);
	_plus_nrf->attach_sender_callback_beacon_rx_finished(this, &Sender::beacon_rx_finished);
	_plus_nrf->attach_sender_callback_ping_rx_finished(this, &Sender::ping_rx_finished);
#endif
};



void Sender::init(void){
	SENDER_INFO("[SEN] Init.\n");

#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
	_ping_man.last_tx_time = _sender_timer.read_ms();
	SENDER_INFO("[SEN] _ping_man.last_tx_time=%d\n", _ping_man.last_tx_time);
#endif


#if defined(TARGET_BYZANCE_BUSKITG2)
    _ping_man.last_rx_time = _sender_timer.read_ms();
    SENDER_INFO("[SEN] _ping_man.last_rx_time=%d\n", _ping_man.last_rx_time);
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2)
	_radio_man.last_beacon_rx_time = _sender_timer.read_ms();
	_radio_man.new_beacon = false;
	_ping_man.last_rx_time = _sender_timer.read_ms();
	SENDER_INFO("[SEN] _ping_man.last_rx_time=%d, _radio_man.last_beacon_rx_time=%d\n", _ping_man.last_rx_time, _radio_man.last_beacon_rx_time);
#endif

#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
	_thread_sender = new Thread(osPriorityHigh, 3200);
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || \
	defined(TARGET_BYZANCE_BUSKITG2)
	_thread_sender = new Thread(osPriorityHigh, 1500);
#endif

	SENDER_TRACE("[SEN] Vytvoren thread.\n");
	_thread_sender->start(this, &Sender::run);
	SENDER_TRACE("[SEN] Spusten thread.\n");
}


osThreadId Sender::get_my_id(void){
	return _thread_sender_id;
}


/**
 * State machine cele komunikace. Tato vlakno obslujuje veskerou komunikaci po sbernicich.
 * Vlakno je volano podle volby cekaci doby Thread::wait(cakaci_doba_v_ms);, po vetsinu casu vlakno spi.
 * https://developer.mbed.org/questions/4632/Keeping-a-thread-object-alive-without-sp/
 */
void Sender::run(void){
	// Zjistim a ulozim si cislo tohoto threadu.
	_thread_sender_id = osThreadGetId();
	SENDER_INFO("[SEN] _thread_sender_id %p\n", _thread_sender_id);

	while(true){
		// Obsluha operaci nad DevListem
		device_manager();

		// Rizeni vyberu HW adresy bezdratoveho cipu.
		radio_manager();

		// Odesilani a prijimani pingu.
		ping_manager();

		// Zpracovavam zpravy v bufferu a postupne predam k odeslani.
		buffer_processing();

		// Vykonavani cinnosti samotneho protokolu.
		#if defined(TARGET_BYZANCE_YODAG2) || \
			defined(TARGET_BYZANCE_YODAG3E)
			_plus_rs485->state_machine();
			_plus_nrf->state_machine();
		#elif defined(TARGET_BYZANCE_BUSKITG2)
			_plus_rs485->state_machine();
		#elif defined(TARGET_BYZANCE_WRLSKITG2)
			_plus_nrf->state_machine();
		#endif


		// Pockam na dany signal.
		osEvent evt = Thread::signal_wait(SGN_SENDER_SPI_ISR_RX, 1);

#if defined(TARGET_BYZANCE_WRLSKITG2) || \
	defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
		// Obsluha vyzvedavani dat pres SPI z bezdratu.
		if (evt.value.signals & SGN_SENDER_SPI_ISR_RX)  {
			_base_nrf->get_pckt()->data_ready();
			SENDER_INFO("SIG\n");
			//Thread::wait(2);								// todo bez wait a continue to nechodi - NRF cip se tvari, ze data posle, ale ve vzduchu nic neni
			continue;
		}
#endif


	   static  uint32_t k = 0, rpt = 0;
	   static  bool ready1, ready2;

		if((k % 3000) == 0){
#if defined(TARGET_BYZANCE_BUSKITG2) || \
	defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
			ready1 =  _plus_rs485->is_ready();
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || \
	defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
			ready2 =  _plus_nrf->is_ready();
#endif
			k = 0;
			rpt++;
			SENDER_INFO("---------------------------------------\n");


#if defined(TARGET_BYZANCE_BUSKITG2) || \
	defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
			SENDER_INFO("RS485 is_ready()=%s    | ",  _plus_rs485->is_ready() ? "TRUE" : "FALSE");
			_plus_rs485->print_ready();
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || \
	defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
			SENDER_INFO("NRF905 is_ready()=%s    | ",  _plus_nrf->is_ready() ? "TRUE" : "FALSE");
			_plus_nrf->print_ready();
#endif
			SENDER_INFO("---------------------------------------\n");

		}
		k++;
	}
}

#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
void Sender::force_enum_with_beacon(bool broadcast, bool brute, int16_t device_index){
	// Odstartovani slozene enuemracena bezdratu.
	_dev_man.sub_state = DEV_MAN_SUB_BEACON_SEND;
	_dev_man.enum_device_index = device_index;
	_dev_man.enum_broadcast = broadcast;
	_dev_man.enum_brute = brute;
	_dev_man.sub_state_cntr = 0;
}
#endif


// todo rozlisovat device drat/bezdrat a ne slepe vsechno posilat
// chjci to vubec na device?
void Sender::force_enum(bool broadcast, bool brute, int16_t device_index){
	SENDER_TRACE("[SEN] force_enum\n");
#if defined(TARGET_BYZANCE_BUSKITG2) || \
	defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
	_plus_rs485->plus_enum_force(broadcast, brute, device_index);
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || \
	defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
	force_enum_with_beacon(broadcast, brute, device_index);
#endif
}

/**
 * Uzivatelska funkce pro odesilani dat pres libovolne rozhrani (RS485/433MHz).
 * Realne je to pridani do odesilaciho bufferu. Funkce se pri problemech pokusi vlozeni opakovat a pomaha
 * si aktivnim cekanim. Z bufferu si zpravy pak sami posilaji.
 *
 * @param pucData 		Pointer na odesilana data (musi byt v pameti po celou dobu odesilani)
 */
MqttBuffer_Err_TypeDef Sender::send_msg(message_struct * msg){
	static bool 	ready = true;
	uint8_t			cntr;
	uint32_t		buff_size;
	string			msg_id;


	SENDER_TRACE("[SEN] send msg\n");
	/*if(ready){
		ready = false;
		cntr = 0;	// Kdyz pridavani dostupne, mohu si mazat citac.*/

		if(_to_send_buffer->lock() == MQTT_BUFFER_OK){
			/*while((_to_send_buffer->add_message(msg) != MQTT_BUFFER_OK) && (cntr < MQTT_BUFF_ADD_REPEAT)){
				cntr++;
				SENDER_DEBUG("[SEN] send_msg: buffer wait (%d/%d)\n", cntr, MQTT_BUFF_ADD_REPEAT);
				Thread::wait(1);
			}
			if(cntr == MQTT_BUFF_ADD_REPEAT){
				SENDER_ERROR("[SEN] send_msg: msg adding to buffer failed\n");
				ready = true;
				_received_buffer->unlock();
				return MQTT_BUFFER_ERROR;
			}*/


			// Zjisti zaplnenost bufferu.
			if((_to_send_buffer->size(&buff_size) != MQTT_BUFFER_OK)){
				SENDER_ERROR("[SEN] send_msg: buffer get size failed\n");
				_to_send_buffer->unlock();
				return MQTT_BUFFER_ERROR;
			}

			// Mam plny buffer? Dojde k preteceni bufferu. Zavolam callback do byzance, nejspis buffer overflow.
			if(buff_size == MQTT_BUFFER_CAPACITY){
				SENDER_ERROR("[SEN] send_msg: buffer full (%d/%d)\n", buff_size, MQTT_BUFFER_CAPACITY);

				if(_byzance_callback_overflow){
					_byzance_callback_overflow.call(OVERFLOW_ERR_MSG_LVL);	// Overflow pochazi z vyssi vrstvy protokolu
				}
				_to_send_buffer->unlock();
				return MQTT_BUFFER_ERROR;
			}

			// Zkusim pridat dalsi msg.
			if(_to_send_buffer->add_message(msg) != MQTT_BUFFER_OK){
				SENDER_ERROR("[SEN] send_msg: msg adding to buffer failed\n");
				_to_send_buffer->unlock();
				return MQTT_BUFFER_ERROR;
			}
			SENDER_DEBUG("[SEN] send_msg: msg added to buffer (%d/%d)\n", buff_size, MQTT_BUFFER_CAPACITY);
			_to_send_buffer->unlock();


		} else {
			SENDER_ERROR("[SEN] send_msg: nepodarilo se add_message\n");
			return MQTT_BUFFER_BUSY;
		}
	//}



#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
	// Vyzvednu message ID a ulozim si ho na hlidani duplucit v zasobniku instrukci.
	// Za tuto kontrolu je zodpovedny Yoda a do Device stejnou instrukci dvakrt nepusti.
	if(get_json_msg_id(msg, &msg_id) == 0){ // Povedl ose ziskat msg ID
		_msg_id_list->add(msg_id);
	}else{
		SENDER_DEBUG("[SEN] send_msg: msg ID NE-pridano - nebyl to JSON: %s\n", msg->payload.c_str());
	}
#endif

	//ready = true;
	return MQTT_BUFFER_OK;
}


#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
uint8_t Sender::send_bin(uint32_t binary_len, int16_t short_id, BIN_TYPE binary_type){
	SENDER_TRACE("[SEN] send bin\n");

	ItfEnum_TypeDef		msg_itf;

	// Zjistim interface. Budu pracovat s Devlistem. Pokud se mi ho nepodari zamknout, hlasim chybu.
	if(DevList::lock() != DEVLIST_OK){
		SENDER_TRACE("[SEN] DevList::lock() failed\n");
		return 2;
	}
	SENDER_TRACE("[SEN][lock] 1\n");
	DevList::get_itf(&msg_itf, short_id);
	DevList::unlock();
	SENDER_TRACE("[SEN][unlock] 1\n");

	// Interface si ulozim.
	_bin_last_interface = msg_itf;

	// Vychozi hodnota.
	_bin_failed = false;

	// Ulozeni ID pro dany device.
	_bin_short_id = short_id;

	SENDER_INFO("[SEN] send_bin: short_id=0x%04X, binary_len=%d, msg_itf=%s (%d)\n", short_id, binary_len, msg_itf == ITF_RS485 ? "ITF_RS485" : ( msg_itf == ITF_NRF ? "ITF_NRF" : "ITF_ERR"), msg_itf);
	if(msg_itf == ITF_RS485){
		return _plus_rs485->send_bin(binary_len, short_id, binary_type);
	}else if(msg_itf == ITF_NRF){
		return _plus_nrf->send_bin(binary_len, short_id, binary_type);
	}
	return 1;	// Nezdarilo se.
}


#else
StateEnum_TypeDef Sender::get_state(void){
	return 	_my_id.state;
}

char * Sender::print_state(void){
	static char string_state[25];

	switch (_my_id.state) {
		case DEV_STATE_UNKNOWN:
			strcpy(string_state, "UNKNOWN");
			break;
		case DEV_STATE_DISCONNECTED:
			strcpy(string_state, "DISCONNECTED");
			break;
		case DEV_STATE_ALIVE:
			strcpy(string_state, "ALIVE");
			break;
		case DEV_STATE_ENUMERATED:
			strcpy(string_state, "ENUMERATED");
			break;
		case DEV_STATE_TIMEOUT:
			strcpy(string_state, "TIMEOUT");
			break;
		case DEV_STATE_DEAD:
			strcpy(string_state, "DEAD");
			break;
		case DEV_STATE_REMOVE:
			strcpy(string_state, "REMOVE");
			break;
		case DEV_STATE_ADD:
			strcpy(string_state, "ADD");
			break;
		case DEV_STATE_ERROR:
			strcpy(string_state, "ERROR");
			break;
		default:
			break;
	}

	return string_state;
}

int16_t Sender::get_my_short_id(void){
	return _my_id.my_short_id;
}
#endif


#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
	uint8_t Sender::send_beacon(uint8_t index){
		int16_t ret1;
		SENDER_BEACON_TRACE("[SEN][BEACON] send_beacon\n");

		// Do payloadu vlozim adresu, na ktere se chci nove bavit a odeslu to. Odeslu to na SERVICE adresu.
		ret1 = _plus_nrf->send_service(_radio_man.addr_backup, index, PLUS_TYPE_BEACON);

		// Pokud se bude skutecne odesilat, zmenim svoji vysilaci adresu. Jinak si necham svoji puvodni.
		// Zaporna cisla jsou chybove stavy.
		if(ret1 >= 0){
			// Nastavim se na SERVICE (na ni beacon poslu). Svoji Rx adresu nemenim, beacon jede bez ACK.
			_base_nrf->get_pckt()->set_nrf_tx_address(RADIO_NRF_ADDRESS_SERVICE);	// Zmena vysilaci adresy.
			SENDER_BEACON_INFO("[SEN][BEACON] Change Tx address: 0x%X\n", _base_nrf->get_pckt()->get_nrf_tx_address());
			SENDER_BEACON_TRACE("[SEN][BEACON] send_beacon OK (ret1=%d))\n", ret1);
			return 0;
		}else{
			SENDER_BEACON_WARNING("[SEN][BEACON] send_beacon FAILED (ret1=%d))\n", ret1);
			return 1;
		}
	}


	uint8_t Sender::send_ping(uint8_t index){
		int16_t ret1, ret2;
		SENDER_PING_INFO("[SEN][PING] send_ping START\n");

		ret1 = _plus_rs485->send_service(_base_nrf->get_pckt()->get_nrf_tx_address(), index, PLUS_TYPE_PING);
		ret2 = _plus_nrf->send_service(_base_nrf->get_pckt()->get_nrf_tx_address(), index, PLUS_TYPE_PING);

		// Zaporna cisla jsou chybove stavy.
		SENDER_PING_DEBUG("[SEN][PING] send_ping  END (ret1=%d, ret2=%d)\n", ret1, ret2);
		if(ret1 < 0){
			return ret1;
		}
		if(ret2 < 0){
			return ret2;
		}
		return 0; 	// Vsechno v poradku.
	}
#endif


	void Sender::ping_manager(void){
		int32_t temp = _sender_timer.read_ms();

#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
		if (_radio_man.state == RADIO_MAN_FINISHED){
			// Odesilam brodcast pingy z Yody.
			if(timeout_expired(temp, _ping_man.last_tx_time, PING_MAN_TX_PERIOD)){

				if(!(_plus_rs485->is_ready() && _plus_nrf->is_ready())){
					_ping_man.last_tx_time  = temp;	//PING_MAN_TX_PERIOD - 300;	// Po 300ms to zkusim znovu.
					SENDER_DEV_MAN_TRACE("[SEN][PING] PING - Sbernice nejsou ready, preskakuju PING manager.\n");
					SENDER_DEV_MAN_INFO("RS485 is_ready()=%s    | ",  _plus_rs485->is_ready() ? "TRUE" : "FALSE");
					_plus_rs485->print_ready();
					SENDER_DEV_MAN_INFO("NRF905 is_ready()=%s    | ",  _plus_nrf->is_ready() ? "TRUE" : "FALSE");
					_plus_nrf->print_ready();

				}

				// Pokud se ping podaril oodeslat, aktualizuju cas.
				if(send_ping() == 0){
					_ping_man.last_tx_time = temp;	// Podarilo se, aktualizace casu.
				}else{
					_ping_man.last_tx_time += 500;	// Za 500ms to zkusim znova.
				}
			}
		}
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2) || \
	defined(TARGET_BYZANCE_BUSKITG2)
		// Kdyz dlouho nedosel ping, je Yoda asi mrtvy nebo Device mimo dosah signalu. Vratim se na service adresu.
		// Kdyz jsem DEV_STATE_DISCONNECTED, ping pro me nic neznamena.
		if(timeout_expired(temp, _ping_man.last_rx_time, PING_MAN_RX_TIMEOUT) && (_my_id.state != DEV_STATE_DISCONNECTED)){
			SENDER_PING_INFO("[SEN][PING] timeout-> zpet na SERVICE ADDRESS (now=%d, var=%d)\n", temp, _ping_man.last_rx_time);

			_ping_man.last_rx_time = temp;			// Ulozim si cas, abych sem neskocil hned znovu.

			// Kdyz jsem pred enuemraci, nemenim stav na disconnected.
			if(_my_id.state != DEV_STATE_UNKNOWN){
				SENDER_PING_TRACE("[SEN][PING] set DEV_STATE_LOST\n");
				_my_id.state = DEV_STATE_LOST;	// Ztratil jsem spojeni, aktualizuju svuj stav.
			}else{
				SENDER_PING_TRACE("[SEN][PING] device state unchanged\n");
			}

#if defined(TARGET_BYZANCE_WRLSKITG2)
			// old _base_nrf->get_pckt()->_nrf905->config_SetRxAddress(RADIO_NRF_ADDRESS_SERVICE);
			// old _base_nrf->get_base()->set_my_radio_address(RADIO_NRF_ADDRESS_SERVICE);
			_base_nrf->get_pckt()->set_nrf_rx_address(RADIO_NRF_ADDRESS_SERVICE);
			_base_nrf->get_pckt()->set_nrf_tx_address(RADIO_NRF_ADDRESS_SERVICE);
			_plus_nrf->restart_enumeration();
#endif
#if defined(TARGET_BYZANCE_BUSKITG2)
			_plus_rs485->restart_enumeration();
#endif
		}
#endif
	}



	void Sender::radio_manager(void){
#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
		int32_t temp;

		switch(_radio_man.state){
			case RADIO_MAN_POWER_UP:
				SENDER_RADIO_MAN_INFO("[SEN][RADIO_MAN] POWER_UP -> ACTIVE.\n")
				_radio_man.state = RADIO_MAN_SEARCHING;
				_radio_man.seeking_start_time = _sender_timer.read_ms();
				_radio_man.scan_cntr = 0;
				_radio_man.addr_cntr = 0;
				_radio_man.send_cntr = 0;


				// Zakladni adresa je generovana podle MAC. Nemelo by se stat, ze budu mit dve duplicitni adresy.
				uint64_t mac;
				get_mac_address(&mac);
				//_my_id.radio_address = (uint32_t)(mac & (uint64_t)0xFFFFFFFF);	// Beru psodnich 32b
				_radio_man.addr_temp = (uint32_t)((mac ^ (uint64_t)RADIO_NRF_ADDRESS_SERVICE) + (rand() % 0xFFFF));	// Beru psodnich 32b
				_base_nrf->get_pckt()->set_nrf_rx_address(_radio_man.addr_temp);
				SENDER_BEACON_INFO("[SEN][RADIO_MAN] Change Tx address: 0x%X\n", _radio_man.addr_temp);
				break;

			case RADIO_MAN_SEARCHING:
				// Projizdim do maximalniho poctu adress - teoreticy by mela stacit prave jedna iterace.
				if(_radio_man.addr_cntr < RADIO_MAN_ADDRESSES){
					// Kazdou adresu scanuju N casovych dilu.
					if(_radio_man.scan_cntr < RADIO_MAN_ATTEMPT){
						if(timeout_expired(_sender_timer.read_ms(), _radio_man.seeking_start_time, 1000 * _radio_man.scan_cntr)){
							SENDER_RADIO_MAN_DEBUG("[SEN][RADIO_MAN] [%d]=%d\n", _radio_man.scan_cntr, _base_nrf->_protocol->get_monitor_radio_cntr());
							_radio_man.scan_cntr++;


							if(_base_nrf->_protocol->get_monitor_radio_cntr() > 6){
								SENDER_RADIO_MAN_ERROR("[SEN][RADIO_MAN] prilis  aktivity na  adrese %p\n", (void*) _radio_man.addr_temp);

								// Posunu se na dalsi adresu.
								if(_radio_man.addr_cntr < RADIO_MAN_ADDRESSES){
									_radio_man.addr_temp += (rand() % RADIO_MAN_STEP_SIZE);	// Nova adresu se generuje s nahodnym inkrementem.
									SENDER_BEACON_INFO("[SEN][BEACON] Change Tx address: 0x%X\n", _radio_man.addr_temp);
								}
								// Inkremenutuju pocitadlo projitych adres.
								_radio_man.addr_cntr++;

								// Merim cas zase od znovu
								_radio_man.seeking_start_time = _sender_timer.read_ms();

								// Prochazet novou adresu zacnu od nulteho pokusu.
								_radio_man.scan_cntr = 0;

								// Zmenim si prijimaci adresu.
								_base_nrf->get_pckt()->set_nrf_rx_address(_radio_man.addr_temp);
								// old _base_nrf->get_pckt()->_nrf905->config_SetRxAddress(_my_id.radio_address);
								SENDER_BEACON_INFO("[SEN][BEACON] NRF New Rx set: 0x%X\n", _radio_man.addr_temp);

								// Vycistim citac pcktu.
								_base_nrf->_protocol->set_monitor_radio_cntr(0);
							}
						}
					}else{
						// Dobehl jsem az sem, byl splnen limit na prichozi pckty. Tuto adresu si necham.
						SENDER_RADIO_MAN_INFO("[SEN][RADIO_MAN] vybrana adresa 0x%08X (cntr=%d)\n", (void*) _radio_man.addr_temp, _base_nrf->_protocol->get_monitor_radio_cntr());
						_radio_man.addr_cntr = RADIO_MAN_ADDRESSES;			// Ukoncim skenovani dalsich adres.
						// _radio_man.addr_backup = _my_id.radio_address;		// Do zalohy si ulozim vybranou pracovni adresu.

						_base_nrf->get_pckt()->set_nrf_rx_address(_radio_man.addr_temp);	// Zmena prijimaci adresy.
						_base_nrf->get_pckt()->set_nrf_tx_address(_radio_man.addr_temp);	// Zmena vysilaci adresy.
						_radio_man.addr_backup = _radio_man.addr_temp;						// Zalozni kopie vybranne adresy.

						// Ulozim si vybranou adresu a svoji odesilaci zmenim docasne na SERVICE (na ni beacon poslu)
						//_radio_man.addr_temp = _my_id.radio_address;
						//_my_id.radio_address = RADIO_NRF_ADDRESS_SERVICE;
						_radio_man.state = RADIO_MAN_FOUND;
					}
				}
				break;

			// Na vsechny device poslu informaci o adrese, kterou jesm vybral.
			case RADIO_MAN_FOUND:
				// Posilat beacony budu s danou periodou (radeji vice, ptz jedu bez ACK na broadcast).
				if(timeout_expired(_sender_timer.read_ms(), _radio_man.seeking_start_time, 20)){
					SENDER_RADIO_MAN_DEBUG("[SEN][RADIO_MAN][RADIO_MAN_FOUND] NRF address backup=0x%08X, Tx=0x%08X, Rx=0x%08X send_beacon\n", _radio_man.addr_backup, _base_nrf->get_pckt()->get_nrf_tx_address(), _base_nrf->get_pckt()->get_nrf_rx_address());

					// Poslu beacon, kde do payloadu vlozim adresu, na ktere se chci nove bavit.
					send_beacon(_radio_man.send_cntr);
					_radio_man.seeking_start_time = _sender_timer.read_ms();
					_beacon_send_time = _sender_timer.read_ms();	// Aktualizace casu (cas odeslani beaconu).
					_radio_man.send_cntr++;
				}
				// Vsechny beacony jsem odeslal, posunu se na dalsi fazi.
				if(_radio_man.send_cntr == RADIO_NRF_BEACCON_CNTR){
					SENDER_RADIO_MAN_DEBUG("[SEN][RADIO_MAN][RADIO_MAN_FOUND] RADIO_MAN_FOUND -> RADIO_MAN_FINISHED\n");

					_radio_man.state = RADIO_MAN_FINISHED;				// Radio manager dokoncil svou praci.
					_dev_man.power_up_time = _sender_timer.read_ms();	// Od teto chvili pocitam timeout pro zapoceti prace device manageru.
					_beacon_send_time = _sender_timer.read_ms();			// Od ted taky zacnu pouzivat periodicke odesilani beaconu
					_ping_man.last_tx_time = _sender_timer.read_ms();
				}
				break;

			// Obsluha periodickeho vysilani beaconu, strida se s pingem.
			case RADIO_MAN_FINISHED:


					temp = _sender_timer.read_ms();
					if(timeout_expired(temp, _radio_man.last_beacon_tx_time, RADIO_MAN_BEACON_TX_PERIOD)){


						if(!( _plus_nrf->is_ready())){
							_radio_man.last_beacon_tx_time  = temp;	//RADIO_MAN_BEACON_TX_PERIOD - 300;	// Po 300ms to zkusim znovu.
							SENDER_DEV_MAN_TRACE("[SEN][BEACON] BEACON - Sbernice nejsou ready, preskakuju RADIO manager.\n");

							SENDER_DEV_MAN_INFO("NRF905 is_ready()=%s    | ",  _plus_nrf->is_ready() ? "TRUE" : "FALSE");
							_plus_nrf->print_ready();
						}


						if(send_beacon() == 0){
							_radio_man.last_beacon_tx_time = temp;		// Aktualizace casi.
							_beacon_send_time = _sender_timer.read_ms();	// Aktualizace casu (cas odeslani beaconu).
						}else{
							_radio_man.last_beacon_tx_time += 500;	// Za 500ms to zkusim znova.
						}
					}

				break;
			default:
				__NOP();
		}
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2)
		int32_t temp = _sender_timer.read_ms();

		// Neprisel novy beacon, neresim nic a koncim ve funkci.
		if(!_radio_man.new_beacon){
			return;
		}

		// Mam novy beacon. Zacala do doby "ID_REPEAT_PERIOD" enuemrace? Jestli ano, nechci se vracet na servnisni adresu.
		// POZOR: cas tiemoutu se modifikuje ve fci void Sender::sender_callback_connection_change(int16_t param)
		if(!timeout_expired(temp, _plus_nrf->get_enum_repeat_time(), ID_REPEAT_PERIOD)){
			SENDER_BEACON_DEBUG("[SEN][BEACON] enuemrace, smazat - now=%d, enum_time=%d (beacon=%d)\n", temp, _plus_nrf->get_enum_repeat_time(), (uint32_t) _radio_man.new_beacon);
			_radio_man.new_beacon = false;		// Beacon jsem zpracoval.
			_ping_man.last_rx_time = temp;		// Refresh ping timeoutu (abych nespadl do resetu enuemrace vlivem timeoutu pingu).
			return;
		}

		// Mam novy beacon. Po zde definovane dobe se vratim na servisni adresu (neuvaznu na servisni adrese).
		if(timeout_expired(temp, _radio_man.last_beacon_rx_time, ID_REPEAT_PERIOD * 2)){
			SENDER_BEACON_INFO("[SEN][BEACON] timeout-> zpet na SERVICE ADDRESS - now=%d, time=%d (beacon=%d)\n", temp, _radio_man.last_beacon_rx_time, (uint32_t) _radio_man.new_beacon);
			_radio_man.new_beacon = false;				// Beacon jsem zpracoval.
			// old _base_nrf->get_pckt()->_nrf905->config_SetRxAddress(RADIO_NRF_ADDRESS_SERVICE);
			// old _base_nrf->get_base()->set_my_radio_address(RADIO_NRF_ADDRESS_SERVICE);

			_base_nrf->get_pckt()->set_nrf_tx_address(RADIO_NRF_ADDRESS_SERVICE);
			_base_nrf->get_pckt()->set_nrf_rx_address(RADIO_NRF_ADDRESS_SERVICE);
		}
#endif
	}



#if defined(TARGET_BYZANCE_WRLSKITG2)
	/**
	 * Prisel beacon, zmenim si adresu na v nem obsazenoMAN] Sbernice nejsou ready, preskakuju device u.
	 */
	void Sender::beacon_rx_finished(uint32_t address, uint8_t index){
		SENDER_BEACON_TRACE("[SEN][BEACON] Rx Finished\n");
		SENDER_BEACON_INFO("[SEN][BEACON] Dosel beacon, prechazim na adresu %p (%d).\n", (void *) address, index);

		_base_nrf->get_pckt()->set_nrf_rx_address(address);				// Zmena prijimaci adresy.
		_base_nrf->get_pckt()->set_nrf_tx_address(address);				// Zmena vysilaci adresy.
		_radio_man.last_beacon_rx_time = _sender_timer.read_ms();		// Poznamenam si cas prijmu beaconu.
		_radio_man.new_beacon = true;									// Flag, ze beacon dorazil.
	}
#endif


#if defined(TARGET_BYZANCE_WRLSKITG2) || \
	defined(TARGET_BYZANCE_BUSKITG2)
	void Sender::ping_rx_finished(uint32_t address, uint8_t index){
		SENDER_PING_TRACE("[SEN][PING] Rx Finished\n");
		_ping_man.last_rx_time = _sender_timer.read_ms();
		SENDER_PING_INFO("[SEN][PING] Dosel ping s adresou %p (%d), time=%d.\n", (void *) address, index, _ping_man.last_rx_time);
	}
#endif




#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
	void Sender::beacon_tx_finished(void){
		SENDER_BEACON_TRACE("[SEN][BEACON] Tx Finished\n");

		// Vezmu si zpatky svoji adresu po odeslani beaconu - odesilaci adresa.
		_base_nrf->get_pckt()->set_nrf_tx_address(_radio_man.addr_backup);
		SENDER_BEACON_INFO("[SEN][BEACON] Change Tx address: 0x%X\n", _base_nrf->get_pckt()->get_nrf_tx_address());

		// Zmenim si adresu pri prijem.
		_base_nrf->get_pckt()->set_nrf_rx_address(_radio_man.addr_backup);
		SENDER_BEACON_INFO("[SEN][BEACON] NRF New Rx set: 0x%X\n", _base_nrf->get_pckt()->get_nrf_rx_address());


		// Presunu se do dalsi faze slozene enumerace.
		if (_dev_man.sub_state == DEV_MAN_SUB_BEACON_WAIT){
			_dev_man.sub_state = DEV_MAN_SUB_ENUM;
		}
	}

	void Sender::ping_tx_finished(void){
		SENDER_PING_TRACE("[SEN][PING] Tx Finished - ping\n");
	}



	void Sender::beacon_tx_failed(void){
		SENDER_BEACON_TRACE("[SEN][BEACON] Tx Failed - beacon\n");

		// Vezmu si zpatky svoji adresu po odeslani beaconu - odesilaci adresa.
		_base_nrf->get_pckt()->set_nrf_tx_address(_radio_man.addr_backup);
		SENDER_BEACON_INFO("[SEN][BEACON] Change Tx address: 0x%X\n", _base_nrf->get_pckt()->get_nrf_tx_address());

		// Zmenim si adresu pri prijem.
		_base_nrf->get_pckt()->set_nrf_rx_address(_radio_man.addr_backup);
		SENDER_BEACON_INFO("[SEN][BEACON] NRF New Rx set: 0x%X\n", _base_nrf->get_pckt()->get_nrf_rx_address());

		SENDER_BEACON_DEBUG("[SEN][BEACON] _dev_man.state=%d, sub_state=%d\n", _dev_man.state, _dev_man.sub_state);
		if(_dev_man.sub_state != DEV_MAN_SUB_DISABLE){
			_dev_man.state = DEV_MAN_ACTIVE;
		}
		SENDER_BEACON_DEBUG("[SEN][BEACON] _dev_man.state=%d, sub_state=%d\n", _dev_man.state, _dev_man.sub_state);
	}



	void Sender::enum_tx_failed(void){
		SENDER_DEBUG("[SEN][ENUM] Tx Failed - enum\n");

		SENDER_DEBUG("[SEN][ENUM] _dev_man.state=%d, sub_state=%d\n", _dev_man.state, _dev_man.sub_state);
		if(_dev_man.sub_state != DEV_MAN_SUB_DISABLE){
			_dev_man.state = DEV_MAN_ACTIVE;
		}
		SENDER_DEBUG("[SEN][ENUM] _dev_man.state=%d, sub_state=%d\n", _dev_man.state, _dev_man.sub_state);
	}
#endif


void Sender::device_manager(void){
#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
	static uint32_t k = 0;
	static int16_t nrf_short_id;


	// Rizeni pro slozenou enumeraci bezdratu (beacon + vlastni enumerace).
	switch(_dev_man.sub_state){
		case DEV_MAN_SUB_BEACON_SEND:
			SENDER_DEV_MAN_TRACE("[SEN][DEV_MAN] DEV_MAN_SUB_BEACON_SEND.\n")

			// Po cas vykonavani slozene enuemrace zakazu hlavni enumeracni proces.
			_dev_man.state_backup = _dev_man.state;
			_dev_man.state = DEV_MAN_DISABLE;

			// Odeslu beacon s komunikacni adresou.
			if(send_beacon(1) != 0){
				_dev_man.sub_state_cntr ++;

				// Pcotam si pokusy, pri prekroceni prestanu.
				if(_dev_man.sub_state_cntr > 12){
					_dev_man.sub_state = DEV_MAN_SUB_DISABLE;	// Substate cast uakazu.
					_dev_man.state = _dev_man.state_backup;		// Obnovim hlavni state machine do puvodniho stavu.
					SENDER_DEV_MAN_ERROR("[SEN][DEV_MAN] A-Vycerpan pocet pokusu (%d).\n", _dev_man.sub_state_cntr);
				}
				break;	// Poslani se nepovedlo, budu opakova tuto fazi
			}
			_beacon_send_time = _sender_timer.read_ms();	// Aktualizace casu (cas odeslani beaconu).

			// Vyresetuju.
			_dev_man.sub_state_cntr = 0;

			// Presunu se do dalsi faze.
			_dev_man.sub_state = DEV_MAN_SUB_BEACON_WAIT;
			break;

		case DEV_MAN_SUB_ENUM:
			SENDER_DEV_MAN_TRACE("[SEN][DEV_MAN] DEV_MAN_SUB_ENUM.\n")

			// FIXME dost mozna neni potreba a zmena adresy na wrlskitu je bleskova
			 Thread::wait(2);

			// Vynutim samotnou enumeraci.
			if(_plus_nrf->plus_enum_force(_dev_man.enum_broadcast, _dev_man.enum_brute, _dev_man.enum_device_index) != 0){
				_dev_man.sub_state_cntr++;

				// Pcotam si pokusy, pri prekroceni prestanu.
				if(_dev_man.sub_state_cntr > 50){
					_dev_man.sub_state = DEV_MAN_SUB_DISABLE;	// Substate cast uakazu.
					_dev_man.state = _dev_man.state_backup;		// Obnovim hlavni state machine do puvodniho stavu.
					SENDER_DEV_MAN_ERROR("[SEN][DEV_MAN] B-Vycerpan pocet pokusu (%d).\n", _dev_man.sub_state_cntr);
				}
				break;	// Poslani se nepovedlo, budu opakova tuto fazi
			}

			// Zpatky povolim hlavni enumeracni proces a zakazu tento case.
			_dev_man.sub_state = DEV_MAN_SUB_DISABLE;	// Substate cast uakazu.
			_dev_man.state = _dev_man.state_backup;		// Obnovim hlavni state machine do puvodniho stavu.
			break;
	}

	// Device manager nejede casteji nez 1x za vterinu
	/*if((k % 200) == 0){
		SENDER_DEV_MAN_INFO("[SEN][DEV_MAN] A state=%d (sub_state=%d, cntr=%d, backup=%d)\n", _dev_man.state, _dev_man.sub_state, _dev_man.sub_state_cntr, _dev_man.state_backup);
	}*/

	// Device manager nejede casteji nez 1x za vterinu
	if((k % DEV_MAN_PERIOD) == 0){
		SENDER_DEV_MAN_INFO("[SEN][DEV_MAN] B state=%d (sub_state=%d, cntr=%d, backup=%d)\n", _dev_man.state, _dev_man.sub_state, _dev_man.sub_state_cntr, _dev_man.state_backup);

		switch(_dev_man.state){
			case DEV_MAN_POWER_UP:
				SENDER_DEV_MAN_INFO("[SEN][DEV_MAN] _radio_man.state=%d\n", _radio_man.state)
				// Pokud jeste nema vybranou adresu, ani se nepokousim poustet device manager.
				if((_radio_man.state == RADIO_MAN_POWER_UP) || (_radio_man.state == RADIO_MAN_SEARCHING) || (_radio_man.state == RADIO_MAN_FOUND)){
					SENDER_DEV_MAN_INFO("[SEN][DEV_MAN] BREAK\n", _radio_man.state)
					break;
				}

				SENDER_DEV_MAN_INFO("[SEN][DEV_MAN] Cteni casu.\n")
				int32_t temp_time2;
				temp_time2= _sender_timer.read_ms();
				// I kdyby podminka vyse prosla, stejne nezacnu drive nez po urcitem case (device potrebuje cas, aby sam mohl zacit s enuemraci po startu).
				if(timeout_expired(temp_time2, _dev_man.power_up_time, DEV_MAN_POWER_UP_TIME)){
					SENDER_DEV_MAN_INFO("[SEN][DEV_MAN] POWER_UP -> ACTIVE.\n")
					_dev_man.state = DEV_MAN_ACTIVE;
				}

				SENDER_DEV_MAN_INFO("[SEN][DEV_MAN] konec case.\n")
				break;

			case DEV_MAN_ACTIVE:
				bool 				saved;
				StateEnum_TypeDef	state;
				ItfEnum_TypeDef 	itf;
				int16_t				short_id;
				unsigned char		activity_cntr;
				int32_t 			temp_time;
				uint8_t				len, index, rand_temp;


				// Budu pracovat s Devlistem. Pokud se mi ho nepodari zamknout, hlasim chybu.
				if(DevList::lock() != DEVLIST_OK){
					SENDER_DEV_MAN_ERROR("[SEN][DEV_MAN] DevList::lock() failed\n");
					break;
				}
				SENDER_DEV_MAN_TRACE("[SEN][lock] 2\n");
				temp_time = _sender_timer.read_ms();
				len = DevList::_list->size();
				rand_temp = (len == 0) ? 0 : (rand() % len);

				if(!(_plus_rs485->is_ready() && _plus_nrf->is_ready())){
					k = DEV_MAN_PERIOD - 300;	// Po 300ms to zkusim znovu.
					SENDER_DEV_MAN_TRACE("[SEN][DEV_MAN] Sbernice nejsou ready, preskakuju device manager.\n");
					SENDER_DEV_MAN_INFO("RS485 is_ready()=%s    | ",  _plus_rs485->is_ready() ? "TRUE" : "FALSE");
					_plus_rs485->print_ready();
					SENDER_DEV_MAN_INFO("NRF905 is_ready()=%s    | ",  _plus_nrf->is_ready() ? "TRUE" : "FALSE");
					_plus_nrf->print_ready();

					DevList::unlock();
					SENDER_DEV_MAN_TRACE("[SEN][unlock] 2 C\n");
					break;
				}

				SENDER_DEV_MAN_INFO("---------------------- (%d/%d)\n", rand_temp, len);
				for (uint16_t i = 0; i < len; i++){
					index = (rand_temp + i) % len;

					// Njadu si prislusne ID, ale porad pristupuju pres index (Device muze mit NEjedinecne default ID).
					if(DevList::get_short_id_at_index(&short_id, index) != DEVLIST_OK){
						SENDER_DEV_MAN_ERROR("[SEN][DEV_MAN] DevList ERROR.\n")
						DevList::unlock();
						SENDER_DEV_MAN_TRACE("[SEN][unlock] 2 A\n");
						break;
					}

					// Nebudu enumerovat device, ktery pred chvili.
					int32_t temp;
					if(DevList::get_time_at_index(&temp, index) != DEVLIST_OK){
						SENDER_DEV_MAN_ERROR("[SEN][DEV_MAN] DevList ERROR.\n");
						DevList::unlock();
						SENDER_DEV_MAN_TRACE("[SEN][unlock] 3\n");
						break;
					}

					// Zkontroluju cas.
					if(!timeout_expired(temp_time, temp, 3200)){
						SENDER_DEV_MAN_TRACE("[SEN][DEV_MAN]now=%d, saved=%d\n", _sender_timer.read_ms(), temp);
						continue;	// CONTINUE -> Devlist necham zatim lock.
					}
					// Aktualizuju si cas.
					DevList::set_time_at_index(index, _sender_timer.read_ms());


					// Kontrola a inkrementace hodnoty activity cntru.
					activity_cntr = 0;
					if(DevList::get_activity_cntr_at_index(&activity_cntr, index) != DEVLIST_OK){
						SENDER_DEV_MAN_ERROR("[SEN][DEV_MAN] DevList ERROR.\n");
						DevList::unlock();
						SENDER_DEV_MAN_TRACE("[SEN][unlock] 4\n");
						break;
					}

					// Vynecham device, u ktereho jsem vycerpal pocet pokusu o enuemraci.
					if(activity_cntr > (DEV_LIST_ACTIVITY_CNTR)){
						continue;	// CONTINUE -> Devlist necham zatim lock.
					}


					if(DevList::is_saved_at_index(&saved, index) != DEVLIST_OK){
						SENDER_DEV_MAN_ERROR("[SEN][DEV_MAN] DevList ERROR.\n")
						DevList::unlock();
						SENDER_DEV_MAN_TRACE("[SEN][unlock] 5\n");
						break;
					}

					if(DevList::get_state_at_index(&state, index) != DEVLIST_OK){
						SENDER_DEV_MAN_ERROR("[SEN][DEV_MAN] DevList ERROR.\n")
						DevList::unlock();
						SENDER_DEV_MAN_TRACE("[SEN][unlock] 6\n");
						break;
					}

					// Podminka a:
					// Device s timto stavem se budu pokouset znovu enumerovat.
					// DEV_STATE_ADD - nove pridane device
					// DEV_STATE_ALIVE - muze byt zaseknuta enuemrace
					// Ulozeny device budu kontrolovat na jeho state.
					// Ucel: reenumerace drive zakazaneho device.
					bool a = (saved && ((state == DEV_STATE_ADD) || (state == DEV_STATE_UNKNOWN) || (state == DEV_STATE_ALIVE)));

					// Podminka b:
					// Zakazani enumerovaneho zarizeni.
					// Ucel: Yoda poslal remove prikaz a Device by mel prestat komunikovat.
					bool b = (!saved && ((state == DEV_STATE_REMOVE)|| (state == DEV_STATE_ALIVE)));

					SENDER_DEV_MAN_DEBUG("[SEN][DEV_MAN] index=%d: a=%d, b=%d, act_cntr=%d\n", index, a, b, activity_cntr);
					if(a || b){
						// Je toto posledni pokus?
						if(activity_cntr == (DEV_LIST_ACTIVITY_CNTR)){
							if(DevList::set_state_at_index(index, DEV_STATE_DEAD) != DEVLIST_OK){
								SENDER_DEV_MAN_ERROR("[SEN][DEV_MAN] DevList ERROR.\n")
								DevList::unlock();
								SENDER_DEV_MAN_TRACE("[SEN][unlock] 7\n");
								break;
							}
							continue;	// Posledni pokus, kaslu na neho a zacnu s dalsim device (CONTINUE -> Devlist necham zatim lock.)
						}

						// Inkrementuju activity cntr - ale jen zde u zarizeni, co splnuji podminky. O ostatni zarizeni se nestaram.
						activity_cntr++;
						if(DevList::set_activity_cntr_at_index(index, activity_cntr) != DEVLIST_OK){
							SENDER_DEV_MAN_ERROR("[SEN][DEV_MAN] DevList ERROR.\n")
							DevList::unlock();
							SENDER_DEV_MAN_TRACE("[SEN][unlock] 8\n");
							break;
						}


						// Zjistim si navic interface zarizeni.
						if(DevList::get_itf_at_index(&itf, index) != DEVLIST_OK){
							SENDER_DEV_MAN_ERROR("[SEN][DEV_MAN] DevList ERROR.\n")
							DevList::unlock();
							SENDER_DEV_MAN_TRACE("[SEN][unlock] 9\n");
							break;
						}
						SENDER_DEV_MAN_DEBUG("[SEN][DEV_MAN] get_itf=%s.\n", itf == ITF_RS485 ? "ITF_RS485" : (itf == ITF_NRF ? "ITF_NRF" : "unknown"));

						// Podle interface rozhodnu o tom, kam prikaz poslat. Kdyz se nevi, poslu na oba.
						SENDER_DEV_MAN_DEBUG("[SEN][DEV_MAN] enum_force(): 0x%03X, itf=%d, state=%d.\n", short_id, itf, state);
						if(itf == ITF_RS485){
							SENDER_DEV_MAN_INFO("----------------------\n");
							SENDER_DEV_MAN_INFO("[SEN][DEV_MAN] enum_force(): ITF_RS485\n");

							// Start enumerace na dratu.
							_plus_rs485->plus_enum_force(false, false, index);
						} else if(itf == ITF_NRF){
							SENDER_DEV_MAN_INFO("----------------------\n");
							SENDER_DEV_MAN_INFO("[SEN][DEV_MAN] enum_force(): ITF_NRF\n");
							// Odstartovani slozene enuemracena bezdratu.
							force_enum_with_beacon(false, false, index);
							_beacon_send_time = _sender_timer.read_ms();	// Aktualizace casu.
						} else{
							SENDER_DEV_MAN_INFO("----------------------\n");
							SENDER_DEV_MAN_INFO("[SEN][DEV_MAN] enum_force(): ITF_RS485 both\n");
							// Start enumerace na dratu.
							_plus_rs485->plus_enum_force(false, false, index);

							SENDER_DEV_MAN_INFO("----------------------\n");
							SENDER_DEV_MAN_INFO("[SEN][DEV_MAN] enum_force(): ITF_NRF both\n");
							// Odstartovani slozene enuemracena bezdratu.
							force_enum_with_beacon(false, false, index);
							_beacon_send_time = _sender_timer.read_ms();	// Aktualizace casu.
						}
						DevList::unlock();
						SENDER_DEV_MAN_TRACE("[SEN][unlock] 10\n");
						break;	// V kazdem behu udelam jen jeden Device, netreba zahlcovat sbernici (ma to nizsi prioritu).
					}
				}
				DevList::unlock();
				SENDER_DEV_MAN_TRACE("[SEN][unlock] 11\n");
				break;
			default:
				__NOP();
		}

		// Periodicky budu vysilat beacon, aby se mohla chytit zarizeni, ktera se restartovala.
		// Yoda si restartu nemusi vsimnout, dokud nebude na device chtit neco dorucit. A zaroven
		// pokud Yoda uz ma celou enuemraci hotovou, nevysilal by se zadny beacon a device by nedostal HW adresu bezdratu.
		if((_radio_man.state == RADIO_MAN_FINISHED) && (timeout_expired(_sender_timer.read_ms(), _beacon_send_time, 5000))){
			SENDER_DEV_MAN_INFO("[SEN][DEV_MAN] BEACON periodic sender.\n");
			_dev_man.state_backup = _dev_man.state;		// Zaloha bezne adresy.
			_beacon_send_time = _sender_timer.read_ms();	// Aktualizace casu (cas odeslani beaconu).
			send_beacon(0);								// Odeslani beaconu.
		}
	}
	k++;
#endif
}



/**
 * Funkce bere msg zpravy (MQTT zpravy, ktere Homer poslal na Device).
 * Msg zpravy (Homer <-> Device) se v Senderu nedeli na vice kousku. Nedeli je ani Plus vrstva.
 * Proto je maximalni velikost celeho posilaneho objemu dat dana hodnotou PROT_PLUS_PCKT_DATA_LEN.
 *
 */
MqttBuffer_Err_TypeDef Sender::buffer_processing(void){
	static uint32_t				buffer_filled = 0;
	static message_struct 		msg;
	static uint8_t 				result_data[MQTT_MAX_PACKET_SIZE];
	static uint16_t				result_data_len;
	static string 				device_full_id;
	static int16_t 				device_short_id;
	static bool					device_saved;
	static ItfEnum_TypeDef		msg_itf;
	static StateEnum_TypeDef	device_state;
	static string				msg_id;


	if(_to_send_buffer->lock() == MQTT_BUFFER_OK){
		// Postupne odesilani dat z bufferu.
		if(_to_send_buffer->size(&buffer_filled) == MQTT_BUFFER_OK){
			// Neni co odesilat, koncim.
			if(buffer_filled == 0){
				_to_send_buffer->unlock();
				return MQTT_BUFFER_OK;
			}

			// Vykopiruju celou zpravu - z bufferu vezmu prvni zpravu.
			if(_to_send_buffer->get_only_message(&msg) != MQTT_BUFFER_OK){
				_to_send_buffer->unlock();
				SENDER_ERROR("[SEN] buffer_processing: get_only_message-MQTT_BUFFER_ERROR\n");
				return MQTT_BUFFER_ERROR;
			}


			// Kontroluju maximalni velikost msg, kterou akceptuji. Kontrola probehne na Device i Yodovi.
			// Homer mohl vygenerovat dlouhou zpravu a stejne tak i Device mohl odpoved prilis dlouze.
			if((msg.payload.length() + msg.topic.length()) > PROT_PLUS_PCKT_DATA_LEN){
				if(_byzance_callback_tx_failed){
					_byzance_callback_tx_failed.call(TX_ERR_MSG_TOO_LONG, &msg);		// Zavolam soukromou formu callbacku s pointerem na msg.
				}
				if(_to_send_buffer->pick_up_message(&msg)!= MQTT_BUFFER_OK){	// Vymazat zpravu z bufferu
					_to_send_buffer->unlock();
					SENDER_ERROR("[SEN] buffer_processing: msg.topic.size()-MQTT_BUFFER_ERROR\n");
					return MQTT_BUFFER_ERROR;
				}
				SENDER_DEBUG("[SEN] buffer_processing: TX_ERR_MSG_TOO_LONG - msg zahozena\n");
				_to_send_buffer->unlock();
				return MQTT_BUFFER_ERROR;
			}


			// Zkontroluju topic name, nulovy je spatne.
			if( msg.topic.size() == 0){
				if(_byzance_callback_tx_failed){
					_byzance_callback_tx_failed.call(TX_ERR_MSG_INVALID, &msg);		// Zavolam soukromou formu callbacku s pointerem na msg.
				}
				if(_to_send_buffer->pick_up_message(&msg)!= MQTT_BUFFER_OK){	// Vymazat zpravu z bufferu
					_to_send_buffer->unlock();
					SENDER_DEBUG("[SEN] buffer_processing: msg.topic.size()-MQTT_BUFFER_ERROR\n");
					return MQTT_BUFFER_ERROR;
				}
				SENDER_DEBUG("[SEN]  buffer_processing: msg.topic.size()==0, msg zahozena\n");
				_to_send_buffer->unlock();
				return MQTT_BUFFER_OK;		// Kaslat na to.
			}


			// Podle targetu se rozhodnu, pres jaky interface to mohu posilat a zjistim short id.
#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
			// Udelam kontrolu duplicit instrukci (Youtrack HW-166)
			// Vyzvednu message ID a ulozim si ho na hlidani duplucit v zasobniku instrukci
			if(get_json_msg_id(&msg, &msg_id) == 0){ // Povedl ose ziskat msg ID
				if(_msg_id_list->state(msg_id) == 0){

					if(_to_send_buffer->pick_up_message(&msg)!= MQTT_BUFFER_OK){	// Vymazat zpravu z bufferu
						SENDER_ERROR("[SEN] buffer_processing: get_json_msg_id-MQTT_BUFFER_ERROR\n");
						_to_send_buffer->unlock();
						return MQTT_BUFFER_ERROR;
					}
					SENDER_DEBUG("[SEN] send_msg: uz vyresena, zahodim ji, ID \"%s\"\n", msg_id.c_str());
					_to_send_buffer->unlock();
					return MQTT_BUFFER_OK;	// Kaslat na to.
				}else{
					//SENDER_INFO("[SEN] send_msg: instrukci s ID \"%s\" zkusim poslat\n", msg_id.c_str());
				}
			}else{
				SENDER_DEBUG("[SEN] send_msg: ID NE-pridano - nebyl to JSON: %s\n", msg.payload.c_str());
			}


			// Budu pracovat s Devlistem. Pokud se mi ho nepodari zamknout, hlasim chybu.
			if(DevList::lock() != DEVLIST_OK){
				SENDER_ERROR("[SEN] DevList::lock() failed\n");
				_to_send_buffer->unlock();
				return MQTT_BUFFER_BUSY;
			}

			SENDER_TRACE("[SEN][lock] 3\n");
			// Vyctu si ze zpravy Full ID
			// Topic je ve tvaru 001200224247430E20363439/nazev_subtopicu, kde full ID je IF koncoveho device
			device_full_id = msg.topic.substr(0, FULL_ID_LENGTH);
			// K validnimu Full ID si najdu Short ID.
			if(DevList::get_short_id(&device_short_id, device_full_id.c_str()) != DEVLIST_OK){
				if(_byzance_callback_tx_failed){
					_byzance_callback_tx_failed.call(TX_ERR_MSG_DEV_NOT_IN_LIST, &msg);	// Zavolam soukromou formu callbacku s pointerem na msg.
				}
				_to_send_buffer->pick_up_message(&msg);	// Vymazat zpravu z bufferu
				SENDER_ERROR("[SEN] Device neni v DevListu, msg zahozena\n");
				_to_send_buffer->unlock();
				DevList::unlock();
				SENDER_TRACE("[SEN][unlock] 12\n");
				return MQTT_BUFFER_OK;	// Kaslat na to.
			}

			// Zkontroluju, jestli se mam s danym Device vubec bavit, tj. kdyz neni saved -> nebavim se s nim
			if((DevList::is_saved(&device_saved, device_short_id) != DEVLIST_OK) || (device_saved == false)){
				if(_byzance_callback_tx_failed){
					_byzance_callback_tx_failed.call(TX_ERR_MSG_NOT_SAVED, &msg);	// Zavolam soukromou formu callbacku s pointerem na msg.
				}
				_to_send_buffer->pick_up_message(&msg);	// Vymazat zpravu z bufferu
				SENDER_ERROR("[SEN] Device is_saved == false, msg zahozena\n");
				_to_send_buffer->unlock();
				DevList::unlock();
				SENDER_TRACE("[SEN][unlock] 13\n");
				return MQTT_BUFFER_OK;	// Kaslat na to.
			}

			// Zkontroluju, jaky ma device status -> bavim se jen s temi se stavem "STATE_ENUMERATED" (StateEnum_TypeDef)
			if((DevList::get_state(&device_state, device_short_id) != DEVLIST_OK) ||
					!((device_state == DEV_STATE_ENUMERATED) || (device_state == DEV_STATE_TIMEOUT))){
				if(_byzance_callback_tx_failed){
					_byzance_callback_tx_failed.call(TX_ERR_MSG_NOT_ENUMERATED, &msg);	// Zavolam soukromou formu callbacku s pointerem na msg.
				}
				_to_send_buffer->pick_up_message(&msg);	// Vymazat zpravu z bufferu
				SENDER_ERROR("[SEN] Device state != STATE_ENUMERATED || STATE_TIMEOUT, msg zahozena\n");
				_to_send_buffer->unlock();
				DevList::unlock();
				SENDER_TRACE("[SEN][unlock] 14\n");
				return MQTT_BUFFER_OK;	// Kaslat na to.
			}

			// Pokud vycteni FULL ID hodilo chybu, nevim, kam zpravu poslat a zahodim ji.
			if((DevList::get_itf(&msg_itf, device_full_id.c_str()) != DEVLIST_OK) || (msg_itf == ITF_ERROR)) {
				if(_byzance_callback_tx_failed){
					_byzance_callback_tx_failed.call(TX_ERR_MSG_UNKNOWN_ITF, &msg);	// Zavolam soukromou formu callbacku s pointerem na msg.
				}
				_to_send_buffer->pick_up_message(&msg);	// Vymazat zpravu z bufferu
				SENDER_ERROR("[SEN] msg_itf == ITF_ERR, msg zahozena\n");
				_to_send_buffer->unlock();
				DevList::unlock();
				SENDER_TRACE("[SEN][unlock] 15\n");
				return MQTT_BUFFER_OK;	// Kaslat na to.
			}
			DevList::unlock();
			SENDER_TRACE("[SEN][unlock] 16\n");
#endif
#if defined(TARGET_BYZANCE_BUSKITG2)
			msg_itf = ITF_RS485;
			device_short_id = SHORT_ID_YODA;
			device_full_id = "";
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2)
			msg_itf = ITF_NRF;
			device_short_id = SHORT_ID_YODA;
			device_full_id = "";
#endif
			SENDER_TRACE("[SEN] destination full_id=%s, ITF=%s (%d)\n", device_full_id.c_str(), msg_itf == ITF_RS485 ? "ITF_RS485" : ( msg_itf == ITF_NRF ? "ITF_NRF" : "ITF_ERR"), msg_itf);


#if defined(TARGET_BYZANCE_YODAG2)
			// Useknu prefix full_id_device z topic name
			//SENDER("TOPIC puvodni: \"%s\"\n", msg.topic.c_str());
			msg.topic.assign(msg.topic.substr(FULL_ID_LENGTH + 1, msg.topic.length() - FULL_ID_LENGTH + 1));
			//SENDER("TOPIC novy: \"%s\"\n", msg.topic.c_str());
#endif
			// Prevedu data z msg na pole bytu a jeho delku.
			convert_mqtt_to_protocol(result_data, &result_data_len, msg.topic.c_str(), (uint16_t)msg.topic.size(), msg.payload.c_str(), (uint16_t)msg.payload.size());


			switch(msg_itf){
#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E) || \
	defined(TARGET_BYZANCE_BUSKITG2)
				case ITF_RS485:
					// Necham to odeslat pres RS485.
					//if(_plus_rs485->is_ready()){
					if(!_plus_rs485->plus_queue_busy(PLUS_TYPE_USER)){
						SENDER_INFO("[SEN] RS485 ready -> send\n");
						// Pro nezaporne hodnoty se vyslani podarilo a lze msg vyhodit z bufferu
						if(_plus_rs485->send_user(result_data, result_data_len, device_short_id) >= 0){
							_to_send_buffer->pick_up_message(&msg);	// Vymazat z bufferu
							break;
						}
					}
					//SENDER("[Sender:run] RS485 busy -> sending will be repeated\n");
					break;
#endif


#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E) || \
	defined(TARGET_BYZANCE_WRLSKITG2)
				case ITF_NRF:
					// Necham to odeslat pres NRF.
					//if(_plus_nrf->is_ready()){
					if(!_plus_nrf->plus_queue_busy(PLUS_TYPE_USER)){
						SENDER_INFO("[SEN] NRF ready -> send\n");
						// Pro nezaporne hodnoty se vyslani podarilo a lze msg vyhodit z bufferu
						if(_plus_nrf->send_user(result_data, result_data_len, device_short_id) >= 0){
							_to_send_buffer->pick_up_message(&msg);	// Vymazat z bufferu
							break;
						}
					}
					//SENDER("[Sender:run] NRF busy -> sending will be repeated\n");
					break;
#endif
				default:
					// Zprava, co nepatri ani na jeden ITF se zahodi (takova by vubec existovat nemela).
					if(_byzance_callback_tx_failed){
						_byzance_callback_tx_failed.call(TX_ERR_MSG_UNKNOWN_ITF, &msg);	// Zavolam soukromou formu callbacku s pointerem na msg.
					}
					_to_send_buffer->pick_up_message(&msg);	// Vymazat z bufferu
					SENDER_ERROR("[SEN] MSG with unknown interface -> delete msg\n");
			}
		}else{
			SENDER_ERROR("[SEN] _to_send_buffer->size ERROR\n");
			_to_send_buffer->unlock();
			return MQTT_BUFFER_ERROR;
		}
		_to_send_buffer->unlock();
		return MQTT_BUFFER_OK;
	} else {
		SENDER_ERROR("[SEN] add_rx_msg_helper: nepodarilo se add_message\n");
		return MQTT_BUFFER_BUSY;
	}
}





void Sender::attach_byzance_callback_rx_finished(void (*function)(const message_struct * msg)){
	_byzance_callback_rx_finished = callback(function);
}
void Sender::attach_byzance_callback_tx_finished(void (*function)(const message_struct * msg)){
	_byzance_callback_tx_finished = callback(function);
}
void Sender::attach_byzance_callback_overflow(void (*function)(uint8_t)){
	_byzance_callback_overflow = callback(function);
}
void Sender::attach_byzance_callback_tx_failed(void (*function)(uint8_t, message_struct *)){
	_byzance_callback_tx_failed = callback(function);
}


#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
void Sender::attach_byzance_callback_new_device_found(void (*function)(char *)){
	_byzance_callback_new_device_found = callback(function);
}


void Sender::attach_dev_list(DevList * dev_list){
	_p_dev_list = dev_list;
}
#endif

#if defined(TARGET_BYZANCE_BUSKITG2) || \
	defined(TARGET_BYZANCE_WRLSKITG2)
void Sender::attach_byzance_callback_connected(void (*function)(int16_t)){
	_byzance_callback_connection_change = callback(function);
}
void Sender::attach_byzance_callback_binary_transfered(void (*function)(uint8_t)){
	_byzance_callback_binary_transfered = callback(function);
}
#endif


void Sender::attach_watchdog(Watchdog * wd){
    SENDER_TRACE("[SEN] attach_watchdog entered\n");
    if(wd != NULL){
        _wd = wd;

#if defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_YODAG2)
        _plus_rs485->attach_watchdog(wd);
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_YODAG2)
        _plus_nrf->attach_watchdog(wd);
#endif
        return;
    }
    SENDER_ERROR("[SEN] attach_watchdog failed\n");
}


void Sender::attach_int_mem(IntMem * int_mem){
	#if defined(TARGET_BYZANCE_BUSKITG2)
		_plus_rs485->attach_int_mem(int_mem);
	#endif
	#if  defined(TARGET_BYZANCE_WRLSKITG2)
		_plus_nrf->attach_int_mem(int_mem);
	#endif
}



/**
 * Kolik zprav je prijata protokolem a ceka na predani do Brokera (= ceka na vyzvednuti ze Senderu).
 */
MqttBuffer_Err_TypeDef Sender::get_received_message_buffer_size(uint32_t * par){
	if(_received_buffer->lock() == MQTT_BUFFER_OK){
		if(_received_buffer->size(par) == MQTT_BUFFER_OK){
			_received_buffer->unlock();
			return MQTT_BUFFER_OK;
		}else{
			_received_buffer->unlock();
			return MQTT_BUFFER_ERROR;
		}
	} else {
		SENDER_ERROR("[SEN] nepodarilo se ziskat msg buffer size\n");
		return MQTT_BUFFER_BUSY;
	}
}

/**
 * Vyjme z msg bufferu nejstarsi zpravu, ktera ceka na predani do Brokera (= ceka na vyzvednuti ze Senderu).
 */
MqttBuffer_Err_TypeDef Sender::get_received_message_pick_up(message_struct * msg){
	if(_received_buffer->lock() == MQTT_BUFFER_OK){
		if(_received_buffer->pick_up_message(msg) == MQTT_BUFFER_OK){
			_received_buffer->unlock();
			return MQTT_BUFFER_OK;
		}else{
			_received_buffer->unlock();
			return MQTT_BUFFER_ERROR;
		}
	} else {
		SENDER_ERROR("[SEN] nepodarilo se vyjmout msg z mqtt bufferu\n");
		return MQTT_BUFFER_BUSY;
	}
}



/**
 * V teto funkci je otazka, jak se postavit k velikostem bufferu.
 * Msg zpravy (Homer <-> Device) se v Senderu nedeli na vice kousku. Nedeli je ani Plus vrstva.
 * Proto je maximalni velikost celeho posilaneho objemu dat dana hodnotou PROT_PLUS_PCKT_DATA_LEN.
 * Tato fce konvertuje ze Senderu do MQTT, coz je s buffery relativne v pohode. Horsi je to na druhou stranu.
 */
void Sender::add_rx_msg_convertor(uint8_t * data, message_struct * msg){
	static char  			topic_name[MQTT_MAX_TOPIC_SIZE];
	static uint16_t			topic_name_len;
	static char  			payload[PROT_PLUS_PCKT_DATA_LEN];
	static uint16_t			payload_len;

	convert_protocol_to_mqtt(topic_name, &topic_name_len, payload, &payload_len, data, NULL);

	msg->topic.assign(topic_name, topic_name_len);
	msg->payload.assign(payload, payload_len);

	SENDER_DEBUG("[SEN] add_msg_convertor: topic=%s (%dB), payload=%dB\n", msg->topic.c_str(), msg->topic.size(), msg->payload.size());
}


MqttBuffer_Err_TypeDef Sender::add_rx_msg_helper(message_struct * msg, int16_t device_short_id){
	uint32_t				buff_size;
	char 					*full_id;
	StateEnum_TypeDef		state;
	bool					saved;

	// Msg prijmute od Device do Yody se posilaji do Homera.
	// V topic name chybi cast s Full ID device a ta se zde doplnuje.
	// Take zde probiha kontrola stata/saved informaci device.
#if defined(TARGET_BYZANCE_YODAG2)
	SENDER_INFO("[SEN] TOPIC prijaty od Device: \"%s\"\n", msg->topic.c_str());

	// Budu pracovat s Devlistem. Pokud se mi ho nepodari zamknout, hlasim chybu.
	if(DevList::lock() != DEVLIST_OK){
		SENDER_ERROR("[SEN] DevList::lock() failed\n");
		return MQTT_BUFFER_BUSY;
	}
	SENDER_TRACE("[SEN][lock] 4\n");

	// Vyctu Full ID
	if(DevList::get_full_id(&full_id, device_short_id) != DEVLIST_OK){
		SENDER_ERROR("[SEN] DevList ERROR - msg zahozena.\n")
		DevList::unlock();
		SENDER_TRACE("[SEN][unlock] 17 A\n");
		return MQTT_BUFFER_ERROR;
	}
	SENDER_INFO("[SEN] Device 0x%02X, %s\n", device_short_id,  full_id);

	// Zjistim, jestli je zarizeni ulozeno?
	if(DevList::is_saved(&saved, device_short_id) != DEVLIST_OK){
		SENDER_ERROR("[SEN] DevList ERROR - msg zahozena.\n")
		DevList::unlock();
		SENDER_TRACE("[SEN][unlock] 17 B\n");
		return MQTT_BUFFER_ERROR;
	}

	// Pokud neni ulozeno, takove zpravy do homera jit vubec nemaji.
	if(saved == false){
		SENDER_ERROR("[SEN] Device not saved - msg zahozena.\n")
		DevList::unlock();
		SENDER_TRACE("[SEN][unlock] 17 C\n");
		return MQTT_BUFFER_ERROR;
	}


	// Zjistim stav zarizeni
	if(DevList::get_state(&state, device_short_id) != DEVLIST_OK){
		SENDER_ERROR("[SEN] DevList ERROR - msg zahozena.\n")
		DevList::unlock();
		SENDER_TRACE("[SEN][unlock] 17 C\n");
		return MQTT_BUFFER_ERROR;
	}


	// Zpravy od zarizenimi s nevhodnymi stavy zahodim.
	if(!((state == DEV_STATE_ENUMERATED) || (state == DEV_STATE_ADD) || (state == DEV_STATE_TIMEOUT) || (state == DEV_STATE_DEAD))){
		SENDER_ERROR("[SEN] Bad Device state %d - msg zahozena.\n", state)
		DevList::unlock();
		SENDER_TRACE("[SEN][unlock] 17 D\n");
		return MQTT_BUFFER_ERROR;
	}

	// Pokud prisla msg od mrtveho device, timto ho zacnu povazovat zase za zivy.
	if((state == DEV_STATE_TIMEOUT) || (state == DEV_STATE_DEAD)){
		SENDER_INFO("[SEN] Prisla msg od device (0x%03X, %s), ktery mel divny stav: %d. Zmena na ENUMERATED.\n", device_short_id, full_id, state);
		if(DevList::set_state(device_short_id, DEV_STATE_ENUMERATED) != DEVLIST_OK){
			SENDER_ERROR("[SEN] DevList ERROR - msg NEBUDU zahazovat.\n", state)
		}else{
			SENDER_INFO("[SEN] Zmena state uspesna.\n");
		}
	}

	msg->topic.insert(0, full_id);						// Pridam Full ID - insert udela kopii dat.
	msg->topic.insert(FULL_ID_LENGTH, 1, '/');			// Doplnim lomitko mezi topicy - insert udela kopii dat.
	DevList::unlock();									// Uvolnim az po pridani kopie.
	SENDER_TRACE("[SEN][unlock] 17 E\n");
	SENDER_DEBUG("[SEN] TOPIC doplneny o full id: \"%s\"\n", msg->topic.c_str());
#endif


	if(_received_buffer->lock() == MQTT_BUFFER_OK){
		// Zjisti zaplnenost bufferu.
		if((_received_buffer->size(&buff_size) != MQTT_BUFFER_OK)){
			SENDER_ERROR("[SEN] add_rx_msg_helper: buffer get size failed\n");
			_received_buffer->unlock();
			return MQTT_BUFFER_ERROR;
		}

		// Mam plny buffer? Dojde k preteceni bufferu. Zavolam callback do byzance, nejspis buffer overflow.
		if(buff_size == MQTT_BUFFER_CAPACITY){
			if(_byzance_callback_overflow){
				_byzance_callback_overflow.call(OVERFLOW_ERR_MSG_LVL);	// Overflow pochazi z vyssi vrstvy protokolu
			}
			_received_buffer->unlock();
			return MQTT_BUFFER_ERROR;
		}

		// Zkusim pridat dalsi msg.
		if(_received_buffer->add_message(msg) != MQTT_BUFFER_OK){
			SENDER_ERROR("[SEN] add_rx_msg_helper: msg adding to buffer failed\n");
			_received_buffer->unlock();
			return MQTT_BUFFER_ERROR;
		}

		SENDER_DEBUG("[SEN] add_rx_msg_helper: msg added to buffer (%d/%d)\n", buff_size, MQTT_BUFFER_CAPACITY);
		_received_buffer->unlock();
		return MQTT_BUFFER_OK;
	} else {
		SENDER_ERROR("[SEN] add_rx_msg_helper: nepodarilo se add_message\n");
		return MQTT_BUFFER_BUSY;
	}
}

uint32_t Sender::get_stack_size(void) {
	return _thread_sender->stack_size();
}

uint32_t Sender::get_free_stack(void) {
	return _thread_sender->free_stack();
}

uint32_t Sender::get_used_stack(void) {
	return _thread_sender->used_stack();
}

uint32_t Sender::get_max_stack(void) {
	return _thread_sender->max_stack();
}

Thread::State Sender::get_thread_state(void){
	return _thread_sender->get_state();
}

osPriority Sender::get_priority(void){
	return _thread_sender->get_priority();
}

#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
uint32_t Sender::get_update_status(int16_t * short_id, bool * failed) {
	if(_bin_last_interface == ITF_RS485){
		SENDER_DEBUG("[SEN] get_update_status: jsem uvnitr RS485\n\n");
		*short_id = _bin_short_id;
		*failed = _bin_failed;
		return _plus_rs485->get_update_status();

	}else if(_bin_last_interface == ITF_NRF){
		SENDER_DEBUG("[SEN] get_update_status: jsem uvnitr NRF\n\n");
		*short_id = _bin_short_id;
		*failed = _bin_failed;
		return _plus_nrf->get_update_status();
	}else {
		SENDER_ERROR("[SEN] get_update_status: Ani NRF, ani RS485.\n");
		return 0;
	}
}
#endif


/**
 * Fce je volana z PLUS vrtvy - plus vrtsva prenesla pole dat, reprezentujici msg.
 */
void Sender::sender_callback_rx_finished(uint8_t * data, uint16_t data_len, int16_t src_short_id){
	static message_struct 	msg;
	static string			msg_id;

	SENDER_TRACE("[SEN] Rx Finished - user\n");
	SENDER_DEBUG("[SEN] callback RX: 0x%02X, len=%dB\n", src_short_id, data_len);

	add_rx_msg_convertor(data, &msg);
	SENDER_INFO("[SEN] topic \"%s\"\n", msg.topic.c_str());
	SENDER_DEBUG("[SEN] payload length=%d, topic length=%d\n", msg.payload.length(), msg.topic.length());
	SENDER_DEBUG("[SEN] payload substring \"%s...\"\n\n", msg.payload.substr(0, 120).c_str());


	// Za kontrolu MessageId v JSONech je zodpovedny Yoda a do Device stejnou instrukci dvakrt nepusti.
	// Vyzvednu message ID a ulozim si ho na hlidani duplucit v zasobniku instrukci
#if defined(TARGET_BYZANCE_YODAG2)
	if(get_json_msg_id(&msg, &msg_id) == 0){ // Povedl ose ziskat msg ID
		SENDER_INFO("[SEN] vymazano MSG ID #%d (%s).\n", _msg_id_list->remove(msg_id), msg_id.c_str());
	}else{
		SENDER_DEBUG("[SEN] MSG ID NEbylo vymazano (neni to JSON).\n");
	}
#endif
	// Predam prijatou zpravu do prijimaciho bufferu.
	if(add_rx_msg_helper(&msg, src_short_id) == MQTT_BUFFER_OK) {
		SENDER_TRACE("[SEN] MSG pridana do Rx bufferu.\n");
		if(_byzance_callback_rx_finished){
			_byzance_callback_rx_finished.call(&msg);	// Zavolam callback do byzance
		}
	}else{
		SENDER_ERROR("[SEN] MSG predavana do Rx bufferu byla odmitnuta.\n");
	}
}


// Fce je volana z PLUS vrtvy.
void Sender::sender_callback_tx_finished(uint8_t * data, uint16_t data_len, int16_t src_short_id){
	static message_struct 	msg;

	//SENDER_ERROR("[SEN] FIXME potreba poresit, vynacham callback do senderu\n");
	//return;
	SENDER_ERROR("[SEN] FIXME potreba poresit\n\n");


	SENDER_TRACE("[SEN] Tx Finished - user\n");
	SENDER_DEBUG("[SEN] callback TX: 0x%02X, len=%dB\n", src_short_id, data_len);
	add_rx_msg_convertor(data, &msg);

	if(_byzance_callback_tx_finished){
		_byzance_callback_tx_finished.call(&msg);
	}

	SENDER_ERROR("[SEN] FIXME vyreseno\n\n");

}


// Fce je volana z PLUS vrtvy.
void Sender::sender_callback_overflow(uint8_t type){
	SENDER_TRACE("[SEN] Overflow - user\n");
	if(_byzance_callback_overflow){
		_byzance_callback_overflow.call(type);
	}
}

// Fce je volana z PLUS vrtvy, chyby ovlivnuji err cntr daneho device. Az nabyde cntr dane hodnoty, vola se err callback ze senderu.
void Sender::sender_callback_tx_failed(uint8_t * data, uint16_t data_len, int16_t dest_short_id){
	SENDER_TRACE("[SEN] Tx Failed - user\n");
#if defined(TARGET_BYZANCE_YODAG2)
		unsigned char cnt;

		// Budu pracovat s Devlistem. Pokud se mi ho nepodari zamknout, hlasim chybu.
		if(DevList::lock() != DEVLIST_OK){
			SENDER_ERROR("[SEN] DevList::lock() failed\n");
			return;
		}
		SENDER_TRACE("[SEN][lock] 5\n");
		// Povazuje spodni vrstva device za mrtvy? Podle toho pridam na citaci.
		DevList::increase_timeout_cnt(dest_short_id, 2);

		// Vyctu hodnotu timeout citace.
		DevList::get_timeout_cnt(&cnt, dest_short_id);

		// Neprokrocil jsem uz hranici, kdy je device dead?
		DevList::get_timeout_cnt(&cnt, dest_short_id);

		if (cnt > SENDER_DEAD_LIMIT){
			DevList::set_state(dest_short_id, DEV_STATE_DEAD);
		} else if (cnt > SENDER_TIMEOUT_LIMIT){
			DevList::set_state(dest_short_id, DEV_STATE_TIMEOUT);
		}
		DevList::unlock();
		SENDER_TRACE("[SEN][unlock] 18\n");
#endif
}

#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
// Fce je volana z PLUS vrtvy.
void Sender::sender_callback_new_device_found(char* param){
	SENDER_TRACE("[SEN]    >>> NEW DEVICE FOUND (%s).\n", param);
	if(_byzance_callback_new_device_found){
		_byzance_callback_new_device_found.call(param);
	}
}

// Fce je volana z PLUS vrtvy.
void Sender::sender_callback_bin_failed(uint32_t len, int16_t dest_short_id, BIN_TYPE bin_type){
	SENDER_TRACE("[SEN] BIN failed\n");
	SENDER_DEBUG("[SEN] len=%d, short_id=0x%03X, type=%d\n", len, dest_short_id, bin_type);
	_bin_failed = true;					// Selhalo to.
	_bin_short_id = dest_short_id;		// ID device, kde to selhalo.
}

#else
void Sender::sender_callback_connection_change(int16_t param){
	SENDER_TRACE("[SEN] Connection_change\n");
#if defined(TARGET_BYZANCE_WRLSKITG2)
	_ping_man.last_rx_time = _sender_timer.read_ms();	// Cas me zajima i tady.

	// Muze se stat, ze prijmu beacon kratce po zakazani device (enuemraci obecne). Beacon se zpracovava natsavenim nove adresy, nebo ignoraci, pokud zacnu s enuemraci.
	// Pokud ale dokoncim zakazaovaci enuemraci a pak prijmu beacon, jeste bude platny timeout z enuemrace a beacon es nezpracuje ignoraci a device zustane viset na nastavene adrese.
	// proto po konci enumerace beacon ignoruju (mohl jsem prijmout beacon v jejim prubehu).
	// Navic beacon i ping odesilam po nejdriv po 100od zacatku enuemrace.
	_radio_man.new_beacon = false;	// Beacon jsem zpracoval.
	_plus_nrf->set_enum_repeat_time(_plus_nrf->get_enum_repeat_time() - ID_REPEAT_PERIOD - 10);	// Upravim timeou o hodnotu ID_REPEAT_PERIOD, abych se dostal pod hranici v radio_control_manager (device kod)
#endif
	if(_byzance_callback_connection_change){
		_byzance_callback_connection_change.call(param);
	}
}

void Sender::sender_callback_binary_transfered(uint8_t value){
	SENDER_DEBUG("********************************************\n");
	SENDER_DEBUG("thread SENDER\n");
	SENDER_DEBUG("stack size = %d\n", _thread_sender->stack_size());
	SENDER_DEBUG("free stack = %d\n", _thread_sender->free_stack());
	SENDER_DEBUG("used stack = %d\n", _thread_sender->used_stack());
	SENDER_DEBUG("max stack = %d\n", _thread_sender->max_stack());
	SENDER_DEBUG("********************************************\n");

	if(_byzance_callback_binary_transfered){
		_byzance_callback_binary_transfered.call(value);
	}
}
#endif



void Sender::data_rx_finished(void){
	//SENDER("[SEN] data_rx_finished - signal set\n");
	osSignalSet(_thread_sender_id, SGN_SENDER_SPI_ISR_RX);
}

#endif /* BYZANCE_SUPPORTS_PROTOCOL */
