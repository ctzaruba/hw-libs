#include "Sender.h"
#include "MessageIdBuffer.h"


Thread *Sender::_thread_sender;


Sender::Sender(ExtMem * ext_mem){
	_to_send_buffer = new MqttBuffer();
	_received_buffer = new MqttBuffer();

#if defined(TARGET_BYZANCE_YODAG2)
	_sender_timer.start();					// Pustim si Timer pro tuto vrstvu.
	_my_id.my_short_id = SHORT_ID_YODA;
	_bin_last_interface = ITF_UNKNOWN;
	_bus_de = new DigitalIn(Y02);			// BUS_DIR a BUS_DE piny jsou spojeny, aby se neovlivnovaly, je jeden v High Z


	// YODA inicializace
	_base_rs485 = new SerialProtocol(Y05, Y04, 115200, Y03, &_my_id);	// Y3 = dir yoda + exp. board
	_plus_rs485 = new ProtocolPlus<SerialProtocol>(_base_rs485, ITF_RS485);

	// fixme _base_nrf =  new WirelessProtocol(Y17,  Y14, Y16, Y15, Y11, Y19, Y08, Y10, Y12, NC, (int16_t *)&_my_short_id);
	// fixme _plus_nrf = new ProtocolPlus<WirelessProtocol>(_base_nrf, ITF_NRF);					// Y3 = dir yoda + exp. board

	_msg_id_list = new MessageIdBuffer();

	_plus_rs485->attach_ext_mem(ext_mem);
	// fixme _plus_nrf->attach_ext_mem(ext_mem);

	_dev_man.state = DEV_MAN_POWER_UP;
	_dev_man.power_up_time = _sender_timer.read_ms();
#endif



#if defined(TARGET_BYZANCE_BUSKITG2)
	_my_id.my_short_id = SHORT_ID_DEV_DEF;
	_my_id.state = DEV_STATE_UNKNOWN;
	_bus_de = new DigitalIn(PB_7);	// BUS_DIR a BUS_DE piny jsou spojeny, aby se neovlivnovaly, je jeden v High Z
	BYZANCE_UNUSED_ARG(ext_mem);

    // DEVICE inicializace
    _base_rs485 = new SerialProtocol(PA_2, PA_3, 115200, PA_1, &_my_id);	// Pozor, ze BUS_DIR (PA_1) a BUS_DE (PB_7) jsou spojene na buskitu.
    _plus_rs485 = new ProtocolPlus<SerialProtocol>(_base_rs485, ITF_RS485);
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2)
	_my_id.my_short_id = SHORT_ID_DEV_DEF;
	_my_id.state = DEV_STATE_UNKNOWN;
	BYZANCE_UNUSED_ARG(ext_mem);

	// 16 MHz XTAL / 4 -> 4 MHz clock
	HAL_RCC_MCOConfig(RCC_MCO, RCC_MCOSOURCE_HSE, RCC_MCO_DIV4);  // WRLSKIT HSE
	wait_ms(100);

	_base_nrf =  new WirelessProtocol(PB_15, PB_14, PB_13, PB_12, PA_3, PB_7, PA_2, PC_13, PA_1, NC, (int16_t *)&_my_short_id);	// WRLSKIT
	_plus_nrf = new ProtocolPlus<WirelessProtocol>(_base_nrf, ITF_NRF);					// Y3 = dir yoda + exp. board
#endif



#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_BUSKITG2)
	_plus_rs485->attach_sender_callback_rx_finished(this, &Sender::sender_callback_rx_finished);
	_plus_rs485->attach_sender_callback_tx_finished(this, &Sender::sender_callback_tx_finished);
	_plus_rs485->attach_sender_callback_overflow(this, &Sender::sender_callback_overflow);
	_plus_rs485->attach_sender_callback_tx_failed(this, &Sender::sender_callback_tx_failed);
#endif

#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_WRLSKITG2)
// fixme fffffffffffffffffffffffffffff
#ifdef rrrr
	_plus_nrf->attach_sender_callback_rx_finished(this, &Sender::sender_callback_rx_finished);
	_plus_nrf->attach_sender_callback_tx_finished(this, &Sender::sender_callback_tx_finished);
	_plus_nrf->attach_sender_callback_overflow(this, &Sender::sender_callback_overflow);
	_plus_nrf->attach_sender_callback_tx_failed(this, &Sender::sender_callback_tx_failed);
#endif
#endif

#if defined(TARGET_BYZANCE_YODAG2)
	_plus_rs485->attach_sender_callback_new_device_found(this, &Sender::sender_callback_new_device_found);
	_plus_rs485->attach_sender_callback_bin_failed(this, &Sender::sender_callback_bin_failed);

	//_plus_nrf->attach_sender_callback_new_device_found(this, &Sender::byzance_callback_new_device_found);
#endif
#if defined(TARGET_BYZANCE_BUSKITG2)
	_plus_rs485->attach_sender_callback_connection_change(this, &Sender::sender_callback_connection_change);
 	_plus_rs485->attach_sender_callback_binary_transfered(this, &Sender::sender_callback_binary_transfered);
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2)
	// fixme _plus_nrf->attach_sender_callback_connection_change(this, &Sender::byzance_callback_connection_change);
	// fixme _plus_nrf->attach_sender_callback_binary_transfered(this, &Sender::byzance_callback_binary_transfered);
#endif
};



void Sender::init(void){
	_thread_sender = new Thread(osPriorityHigh, 1024);
	_thread_sender->start(this, &Sender::run);

#if defined(TARGET_BYZANCE_YODAG2)
	_plus_rs485->plus_enum_force(SHORT_ID_BROADCAST);	// Vynutim si enumeraci zarizeni
	// FIXME dodelat dodelat dodelat dodelat dodelat dodelat:
	//_plus_nrf->exchange_id_force_start();
#endif
}


/**
 * State machine cele komunikace. Tato vlakno obslujuje veskerou komunikaci po sbernicich.
 * Vlakno je volano podle volby cekaci doby Thread::wait(cakaci_doba_v_ms);, po vetsinu casu vlakno spi.
 * https://developer.mbed.org/questions/4632/Keeping-a-thread-object-alive-without-sp/
 */
void Sender::run(void){
	while(true){
		// Zpracovavam zpravy v bufferu a postupne predam k odeslani.
		buffer_processing();

		// Vykonavani cinnosti samotneho protokolu.
		#if defined(TARGET_BYZANCE_YODAG2)
			_plus_rs485->state_machine();
			// fixme 	_plus_nrf->state_machine();

			device_manager();
		#elif defined(TARGET_BYZANCE_BUSKITG2)
			_plus_rs485->state_machine();
		#elif defined(TARGET_BYZANCE_WRLSKITG2)
			// fixme 	_plus_nrf->state_machine();
		#endif
		Thread::wait(1);

	   static  uint32_t k = 0, rpt = 0;
	   static  bool ready;

		if((k % 1000) == 0){
			ready =  _plus_rs485->is_ready();
			k = 0;
			SENDER("is_ready()=%d\n", ready);
			if(ready == 0){
				rpt++;
				if(rpt > 3){
					_plus_rs485->print_ready();
				}
			}else{
				rpt = 0;
			}
		}
		k++;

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


void Sender::force_enum(int16_t dest_short_id){
	_plus_rs485->plus_enum_force(dest_short_id);
	// todo pridat podporu pro bezdrat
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


	/*while(!ready){
		SENDER("[Sender:send_msg] MQTT_BUFFER_BUSY\n");
		Thread::wait(1);
	}*/

	SENDER("\n");

	if(ready){
		ready = false;
		cntr = 0;	// Kdyz pridavani dostupne, mohu si mazat citac.

		while((_to_send_buffer->add_message(msg) != MQTT_BUFFER_OK) && (cntr < MQTT_BUFF_ADD_REPEAT)){
			cntr++;
			SENDER("[Sender:send_msg] buffer wait (%d/%d)\n", cntr, MQTT_BUFF_ADD_REPEAT);
			Thread::wait(1);
		}
		if(cntr == MQTT_BUFF_ADD_REPEAT){
			SENDER("[Sender:send_msg] msg adding to buffer failed\n");
			ready = true;
			return MQTT_BUFFER_ERROR;
		}
	}

	if(( _to_send_buffer->size(&buff_size) != MQTT_BUFFER_OK)){
		SENDER("[Sender:send_msg] buffer get size failed\n");
	}

	SENDER("[Sender:send_msg] msg added to buffer (%d/%d)\n", buff_size, MQTT_BUFFER_CAPACITY);


#if defined(TARGET_BYZANCE_YODAG2)
	// Vyzvednu message ID a ulozim si ho na hlidani duplucit v zasobniku instrukci.
	// Za tuto kontrolu je zodpovedny Yoda a do Device stejnou instrukci dvakrt nepusti.
	if(get_json_msg_id(msg, &msg_id) == 0){ // Povedl ose ziskat msg ID
		_msg_id_list->add(msg_id);
	}else{
		SENDER("[Sender:send_msg] msg ID NE-pridano - nebyl to JSON: %s\n", msg->payload.c_str());
	}
#endif

	ready = true;
	return MQTT_BUFFER_OK;
}


#if defined(TARGET_BYZANCE_YODAG2)
uint8_t Sender::send_bin(uint32_t binary_len, int16_t short_id, BIN_TYPE binary_type){
	ItfEnum_TypeDef		msg_itf;

	// zjistim interface
	_p_dev_list->get_itf(&msg_itf, short_id);

	// Interface si ulozim.
	_bin_last_interface = msg_itf;

	// Vychozi hodnota.
	_bin_failed = false;

	// Ulozeni ID pro dany device.
	_bin_short_id = short_id;

	SENDER("[Sender:send_bin] short_id=0x%04X, binary_len=%d, msg_itf=%s (%d)\n", short_id, binary_len, msg_itf == ITF_RS485 ? "ITF_RS485" : ( msg_itf == ITF_NRF ? "ITF_NRF" : "ITF_ERR"), msg_itf);
	if(msg_itf == ITF_RS485){
		return _plus_rs485->send_bin(binary_len, short_id, binary_type);
	}else if(msg_itf == ITF_NRF){
		//fixme return plus_nrf->send_bin(binary_len, short_id, binary_type);
	}
	return 1;	// Nezdarilo se.
}


void Sender::exchange_id_force_start(void){
	// fixme _plus_rs485->exchange_id_force_start();	// Vynutim si enumeraci zarizeni
	// fixme _plus_nrf->exchange_id_force_start();
}


#else
StateEnum_TypeDef Sender::is_connected(void){
	return 	_my_id.state;


/*	switch(_my_id.my_short_id){
		case SHORT_ID_DEV_DEF:
			return SHORT_ID_DEV_DEF;
		case SHORT_ID_DEV_ENUM:
			return SHORT_ID_DEV_ENUM;
		case SHORT_ID_DEV_DISABLE:
			return SHORT_ID_DEV_DISABLE;
		case SHORT_ID_YODA:
			return SHORT_ID_YODA;
		default:
			return 0;
	}*/
}

int16_t Sender::get_my_short_id(void){
	// SENDER("[Sender:get_my_short_id] 0x%04X\n", _my_short_id);
	return _my_id.my_short_id;
}
#endif



#if defined(TARGET_BYZANCE_YODAG2)
void Sender::device_manager(void){
	static uint32_t k = 0;

	if((k % 1000) == 0){
		k = 0;
		SENDER_DEV_MAN("[DEV_MAN] entered.\n")

		switch(_dev_man.state){
			case DEV_MAN_POWER_UP:
				// bool timeout_expired(int32_t time_now, int32_t time_old, uint32_t time_out){
				if(timeout_expired(_sender_timer.read_ms(), _dev_man.power_up_time, DEV_MAN_POWER_UP_TIME)){
					SENDER_DEV_MAN("[DEV_MAN] POWER_UP -> ACTIVE.\n")
					_dev_man.state = DEV_MAN_ACTIVE;
					_dev_man.last_index = SHORT_ID_DEV_DEF;	// FIXME Chtelo by to nejakou hezkou init. hodnotu
				}
				break;
			case DEV_MAN_ACTIVE:
				bool 				saved;
				StateEnum_TypeDef	state;
				ItfEnum_TypeDef 	itf;
				int16_t				short_id;
				uint8_t				activity_cntr;


				for (uint16_t i = 0; i < DevList::_list->size(); ++i) {
					if(DevList::get_short_id_at_index(&short_id, i) != DEVLIST_OK){
						SENDER_DEV_MAN_ALL("[DEV_MAN] DevList ERROR.\n")
						break;
					}

					// Nebudu enumerovat ten device, co posledne.
					// Mohl se zaseknout a opakovane pokusy nad nim by zablokovali enuemraci dalsich prvku.
					// Podminka s delkou listu je pro pripad, ze v listi je prave jedno zarizeni.
					if((_dev_man.last_index == i) && (DevList::get_list_length() != 0)){
						continue;
					}

					if(DevList::is_saved_at_index(&saved, i) != DEVLIST_OK){
						SENDER_DEV_MAN_ALL("[DEV_MAN] DevList ERROR.\n")
						break;
					}

					_dev_man.last_index = i;

					if(DevList::get_state_at_index(&state, i) != DEVLIST_OK){
						SENDER_DEV_MAN_ALL("[DEV_MAN] DevList ERROR.\n")
						break;
					}
					SENDER_DEV_MAN("[DEV_MAN] get_state=%d (disconn=%d).\n", state, DEV_STATE_DISCONNECTED);


					if(DevList::get_activity_cntr_at_index(&activity_cntr, i) != DEVLIST_OK){
						SENDER_DEV_MAN_ALL("[DEV_MAN] DevList ERROR.\n")
						break;
					}

					// Vynecham device, u ktereho jsem vycerpal pocet pokusu.
					// Jinym device inkrementuju citac.
					if(activity_cntr > (DEV_LIST_ACTIVITY_CNTR - 1)){
						continue;
					}
					activity_cntr++;
					if(DevList::set_activity_cntr_at_index(i, activity_cntr) != DEVLIST_OK){
						SENDER_DEV_MAN_ALL("[DEV_MAN] DevList ERROR.\n")
						break;
					}
					// Je toto posledni pokus?
					if(activity_cntr == (DEV_LIST_ACTIVITY_CNTR - 1)){
						if(DevList::set_state_at_index(i, DEV_STATE_DEAD) != DEVLIST_OK){
							SENDER_DEV_MAN_ALL("[DEV_MAN] DevList ERROR.\n")
							break;
						}
					}

					// Ulozeny device budu kontrolovat na jeho state.
					// Ucel: reenumerace drive zakazaneho device.
					if(saved){
						SENDER_DEV_MAN("[DEV_MAN] index=%d, short_id=0x%03X.\n", i, short_id);

						// Device s timto stavem se budu pokouset znovu enumerovat.
						// DEV_STATE_ADD - nove pridane device
						// DEV_STATE_ALIVE - muze byt zaseknuta enuemrace
						if((state == DEV_STATE_ADD) || (state == DEV_STATE_ALIVE)){
							if(DevList::get_itf_at_index(&itf, i) != DEVLIST_OK){
								SENDER_DEV_MAN_ALL("[DEV_MAN] DevList ERROR.\n")
								break;
							}
							SENDER_DEV_MAN("[DEV_MAN] get_itf=%s.\n", itf == ITF_RS485 ? "ITF_RS485" : (itf == ITF_NRF ? "ITF_NRF" : "unknown"));


							// Podle interface rozhodnu o tom, kam prikaz poslat. Kdyz se nevi, poslu na oba.
							SENDER_DEV_MAN("[DEV_MAN] enum_force(): 0x%03X.\n", short_id);
							if(itf == ITF_RS485){
								_plus_rs485->plus_enum_force(short_id);
							} else if(itf == ITF_NRF){
								//_plus_nrf->plus_enum_force(short_id);		// TODO nrf cast taky dodelat
							} else{
								_plus_rs485->plus_enum_force(short_id);
								//_plus_nrf->plus_enum_force(short_id);		// TODO nrf cast taky dodelat
							}
							break;	// V kazdem behu udelam jen jeden Device, netreba zahlcovat sbernici (ma to nizsi prioritu).
						}
					}


					// Zakazani enumerovaneho zarizeni.
					// Ucel: Yoda poslal remove prikaz a Device by mel prestat komunikovat.
					if(state == DEV_STATE_REMOVE){
						if(DevList::get_itf_at_index(&itf, i) != DEVLIST_OK){
							SENDER_DEV_MAN_ALL("[DEV_MAN] DevList ERROR.\n")
							break;
						}
						SENDER_DEV_MAN("[DEV_MAN] get_itf=%s.\n", itf == ITF_RS485 ? "ITF_RS485" : (itf == ITF_NRF ? "ITF_NRF" : "unknown"));


						// Podle interface rozhodnu o tom, kam prikaz poslat. Kdyz se nevi, poslu na oba.
						SENDER_DEV_MAN("[DEV_MAN] enum_force(): 0x%03X.\n", short_id);
						if(itf == ITF_RS485){
							_plus_rs485->plus_enum_force(short_id);
						} else if(itf == ITF_NRF){
							//_plus_nrf->plus_enum_force(short_id);		// TODO nrf cast taky dodelat
						} else{
							_plus_rs485->plus_enum_force(short_id);
							//_plus_nrf->plus_enum_force(short_id);		// TODO nrf cast taky dodelat
						}

						break;
					}
				}

				break;
			default:
				__NOP();
		}
	}
	k++;
}
#endif

void Sender::buffer_processing(void){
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


	// Postupne odesilani dat z bufferu.
	if(_to_send_buffer->size(&buffer_filled) == MQTT_BUFFER_OK){
		//SENDER("[Sender:run] filled=%d\n", buffer_filled);

		// Neni co odesilat, koncim.
		if(buffer_filled == 0){
			return;
		}

		// Vykopiruju celou zpravu
		_to_send_buffer->get_only_message(&msg);
		//SENDER("[Sender:run] msg.topic.len=%d, msg.payload.len=%d\n", msg.topic.size(), msg.payload.size());

		// Zkontroluju topic name, nulovy je spatne.
		if( msg.topic.size() == 0){
			_byzance_callback_tx_failed.call(TX_ERR_MSG_INVALID, &msg);	// Zavolam soukromou formu callbacku s pointerem na msg.
			_to_send_buffer->pick_up_message(&msg);	// Vymazat zpravu z bufferu
			SENDER("[Sender:run] msg.topic.size() == 0,  msg zahozena\n");
			return;	// Kaslat na to.
		}


		// Podle targetu se rozhodnu, pres jaky interface to mohu posilat a zjistim short id.
#if defined(TARGET_BYZANCE_YODAG2)
		// Udelam kontrolu duplicit instrukci (Youtrack HW-166)
		// Vyzvednu message ID a ulozim si ho na hlidani duplucit v zasobniku instrukci
		if(get_json_msg_id(&msg, &msg_id) == 0){ // Povedl ose ziskat msg ID
			if(_msg_id_list->state(msg_id) == 0){
				_to_send_buffer->pick_up_message(&msg);	// Vymazat zpravu z bufferu
				SENDER("[Sender:send_msg] uz vyresena, zahodim ji, ID \"%s\"\n", msg_id.c_str());
				return;	// Kaslat na to.
			}else{
				SENDER("[Sender:send_msg] instrukci s ID \"%s\" zkusim poslat\n", msg_id.c_str());
			}
		}else{
			SENDER("[Sender:send_msg] ID NE-pridano - nebyl to JSON: %s\n", msg.payload.c_str());
		}



		// Vyctu si ze zpravy Full ID
		// Topic je ve tvaru 001200224247430E20363439/nazev_subtopicu, kde full ID je IF koncoveho device
		device_full_id = msg.topic.substr(0, FULL_ID_LENGTH);

		// K validnimu Full ID si najdu Short ID.
		if(_p_dev_list->get_short_id(&device_short_id, device_full_id.c_str()) != DEVLIST_OK){
			_byzance_callback_tx_failed.call(TX_ERR_MSG_DEV_NOT_IN_LIST, &msg);	// Zavolam soukromou formu callbacku s pointerem na msg.
			_to_send_buffer->pick_up_message(&msg);	// Vymazat zpravu z bufferu
			SENDER("[Sender:run] Device neni v DevListu, msg zahozena\n");
			return;	// Kaslat na to.
		}

		// Zkontroluju, jestli se mam s danym Device vubec bavit, tj. kdyz neni saved -> nebavim se s nim
		if((_p_dev_list->is_saved(&device_saved, device_short_id) != DEVLIST_OK) || (device_saved == false)){
			_byzance_callback_tx_failed.call(TX_ERR_MSG_NOT_SAVED, &msg);	// Zavolam soukromou formu callbacku s pointerem na msg.
			_to_send_buffer->pick_up_message(&msg);	// Vymazat zpravu z bufferu
			SENDER("[Sender:run] Device is_saved == false, msg zahozena\n");
			return;	// Kaslat na to.
		}

		// Zkontroluju, jaky ma device status -> bavim se jen s temi se stavem "STATE_ENUMERATED" (StateEnum_TypeDef)
		if((_p_dev_list->get_state(&device_state, device_short_id) != DEVLIST_OK) ||
				!((device_state == DEV_STATE_ENUMERATED) || (device_state == DEV_STATE_TIMEOUT))){
			_byzance_callback_tx_failed.call(TX_ERR_MSG_NOT_ENUMERATED, &msg);	// Zavolam soukromou formu callbacku s pointerem na msg.
			_to_send_buffer->pick_up_message(&msg);	// Vymazat zpravu z bufferu
			SENDER("[Sender:run] Device state != STATE_ENUMERATED || STATE_TIMEOUT, msg zahozena\n");
			return;	// Kaslat na to.
		}


		// Pokud vycteni FULL ID hodilo chybu, nevim, kam zpravu poslat a zahodim ji.
		if((_p_dev_list->get_itf(&msg_itf, device_full_id.c_str()) != DEVLIST_OK) || (msg_itf == ITF_ERROR)) {
			_byzance_callback_tx_failed.call(TX_ERR_MSG_UNKNOWN_ITF, &msg);	// Zavolam soukromou formu callbacku s pointerem na msg.
			_to_send_buffer->pick_up_message(&msg);	// Vymazat zpravu z bufferu
			SENDER("[Sender:run] msg_itf == ITF_ERR, msg zahozena\n");
			return;	// Kaslat na to.
		}
#endif
#if defined(TARGET_BYZANCE_BUSKITG2)
		msg_itf = ITF_RS485;
		device_short_id = SHORT_ID_YODA;
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2)
		msg_itf = ITF_NRF;
		device_short_id = SHORT_ID_YODA;
#endif

		//SENDER("[Sender:run] destination full_id=%s, ITF=%s (%d)\n", device_full_id.c_str(), msg_itf == ITF_RS485 ? "ITF_RS485" : ( msg_itf == ITF_NRF ? "ITF_NRF" : "ITF_ERR"), msg_itf);


#if defined(TARGET_BYZANCE_YODAG2)
		SENDER("TOPIC puvodni: \"%s\"\n", msg.topic.c_str());
		// Useknu prefix full_id_device z topic name
		msg.topic.assign(msg.topic.substr(FULL_ID_LENGTH + 1, msg.topic.length() - FULL_ID_LENGTH + 1));

		SENDER("TOPIC novy: \"%s\"\n", msg.topic.c_str());
#endif

		// Prevedu data z msg na pole bytu a jeho delku
		convert_mqtt_to_protocol(result_data, &result_data_len, msg.topic.c_str(), (uint16_t)msg.topic.size(), msg.payload.c_str(), (uint16_t)msg.payload.size());


		switch(msg_itf){
#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_BUSKITG2)
			case ITF_RS485:
				// Necham to odeslat pres RS485.
				if(_plus_rs485->is_ready()){
					SENDER("[Sender:run] RS485 ready -> send\n");
					// Kdyz je volno, odeslu to pres rs485 (fixme mozna dulicitni kontrola),
					// tzn. interface nevysila a ani neprijima data
					if(_plus_rs485->send_data(result_data, result_data_len, device_short_id) == 0){
						_to_send_buffer->pick_up_message(&msg);	// Vymazat z bufferu
						break;
					}
				}
				//SENDER("[Sender:run] RS485 busy -> sending will be repeated\n");
				break;
#endif


#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_WRLSKITG2)
			case ITF_NRF:

				// fixme modkomentovat a radek hnedka pod titmo smazat
				_to_send_buffer->pick_up_message(&msg);	//  smazat !!!


				/*
				// Necham to odeslat pres NRF.
				if(_plus_nrf->is_ready()){
					SENDER("[Sender:run] NRF ready -> send\n");
					// Kdyz je volno, odeslu to pres NRF (fixme mozna dulicitni kontrola),
					// tzn. interface nevysila a ani neprijima data
					if(_plus_nrf->send_data(result_data, result_data_len, device_short_id) == 0){
						_to_send_buffer->pick_up_message(&msg);	// Vymazat z bufferu
						break;
					}
				}
				//SENDER("[Sender:run] NRF busy -> sending will be repeated\n");*/
				break;
#endif
			default:
				// Zprava, co nepatri ani na jeden ITF se zahodi (takova by vubec existovat nemela).
				_byzance_callback_tx_failed.call(TX_ERR_MSG_UNKNOWN_ITF, &msg);	// Zavolam soukromou formu callbacku s pointerem na msg.
				_to_send_buffer->pick_up_message(&msg);	// Vymazat z bufferu
				SENDER("[Sender:run] MSG with unknown interface -> delete msg\n");
		}
	}else{
		SENDER("[Sender:run] MQTT_BUFFER_ERROR....\n");
	}

}





void Sender::attach_byzance_callback_rx_finished(void (*function)(const message_struct * msg)){
	_byzance_callback_rx_finished.attach(function);
}
void Sender::attach_byzance_callback_tx_finished(void (*function)(const message_struct * msg)){
	_byzance_callback_tx_finished.attach(function);
}
void Sender::attach_byzance_callback_overflow(void (*function)(uint8_t)){
	_byzance_callback_overflow.attach(function);
}
void Sender::attach_byzance_callback_tx_failed(void (*function)(uint8_t, message_struct *)){
	_byzance_callback_tx_failed.attach(function);
}


#if defined(TARGET_BYZANCE_YODAG2)
void Sender::attach_byzance_callback_new_device_found(void (*function)(char *)){
	_byzance_callback_new_device_found.attach(function);
}

/*template<typename T>
void attach_byzance_callback_new_device_found(T *object, void (T::*member)(char *)) {
	_byzance_callback_new_device_found.attach(object, member);
}*/

void Sender::attach_dev_list(DevList * dev_list){
	_p_dev_list = dev_list;
}
#endif

#if defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
void Sender::attach_byzance_callback_connected(void (*function)(int16_t)){
	_byzance_callback_connection_change.attach(function);
}
void Sender::attach_byzance_callback_binary_transfered(void (*function)(uint8_t, uint32_t)){
	_byzance_callback_binary_transfered.attach(function);
}
#endif


void Sender::attach_int_mem(IntMem * int_mem){
	#if defined(TARGET_BYZANCE_BUSKITG2)
		_plus_rs485->attach_int_mem(int_mem);
	#endif
	#if  defined(TARGET_BYZANCE_WRLSKITG2)
		_plus_nrf->attach_int_mem(int_mem);
	#endif
}



MqttBuffer * Sender::recieved_buffer(void){
	return _received_buffer;
}



void Sender::add_rx_msg_convertor(uint8_t * data, message_struct * msg){
	static char  			topic_name[MQTT_MAX_TOPIC_SIZE];
	static uint16_t			topic_name_len;
	static char  			payload[MQTT_MAX_PAYLOAD_SIZE];
	static uint16_t			payload_len;

	convert_protocol_to_mqtt(topic_name, &topic_name_len, payload, &payload_len, data, NULL);

	msg->topic.assign(topic_name, topic_name_len);
	msg->payload.assign(payload, payload_len);

	SENDER("[Sender: add_msg_convertor] topic=%s (%dB), payload=%dB\n", msg->topic.c_str(), msg->topic.size(), msg->payload.size());
}


void Sender::add_rx_msg_helper(message_struct * msg, int16_t device_short_id){
	uint8_t					cntr;
	uint32_t				buff_size;
	char 					*full_id;

	cntr = 0;	// Kdyz pridavani dostupne, mohu si mazat citac.

	// Msg prijmute od Device do Yody se posilaji do Homera, ale v topic name chybi cast s Full ID device.
#if defined(TARGET_BYZANCE_YODAG2)
	SENDER("[Sender] TOPIC prijaty od Device: \"%s\"\n", msg->topic.c_str());


	DevList::get_full_id(&full_id, device_short_id);
	msg->topic.insert(0, full_id);	// Pridam Full ID
	msg->topic.insert(FULL_ID_LENGTH, 1, '/');						// Doplnim lomitko mezi topicy.
	SENDER("[Sender] TOPIC doplneny od full id: \"%s\"\n", msg->topic.c_str());
#endif


	while((_received_buffer->add_message(msg) != MQTT_BUFFER_OK) && (cntr < MQTT_BUFF_ADD_REPEAT)){
		cntr++;
		SENDER("[Sender:add_msg_helper] buffer wait (%d/%d)\n", cntr, MQTT_BUFF_ADD_REPEAT);
		Thread::wait(1);
		_received_buffer->size(&buff_size);
		SENDER("SIZE:  %d/%d\n", buff_size, MQTT_BUFFER_CAPACITY);


	}
	if(cntr == MQTT_BUFF_ADD_REPEAT){
		SENDER("[Sender:add_msg_helper] msg adding to buffer failed\n");
		// Zavolam callback do byzance, nejspis buffer overflow.
		_byzance_callback_overflow.call(OVERFLOW_ERR_MSG_LVL);	// Overflow pochazi z vyssi vrstvy protokolu
	}
	_received_buffer->size(&buff_size);
	SENDER("[Sender:add_msg_helper] msg added to buffer (%d/%d)\n", buff_size, MQTT_BUFFER_CAPACITY);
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



#if defined(TARGET_BYZANCE_YODAG2)
uint32_t Sender::get_update_status(int16_t * short_id, bool * failed) {
	if(_bin_last_interface == ITF_RS485){
		SENDER("[get_update_status] jsem uvnitr RS485\n\n");
		*short_id = _bin_short_id;
		*failed = _bin_failed;
		return _plus_rs485->get_update_status();

	}
	return 0;
	// fixme odkomentovat
#ifdef fdgddfg
else if(_bin_last_interface == ITF_NRF){
		SENDER("[get_update_status] jsem uvnitr NRF\n\n");
		*short_id = _plus_nrf->get_p_bin_yoda()->updated_dev_short_id;
		*failed = _plus_nrf->get_p_bin_yoda()->updated_failed;
		return _plus_nrf->get_update_status();
	}else {
		SENDER("[get_update_status] Ani NRF, ani RS485.\n");
		return 0;
	}
#endif
}
#endif


// Fce je volana z PLUS vrtvy - plus vrtsva prenesla pole dat, reprezentujici msg.
void Sender::sender_callback_rx_finished(uint8_t * data, uint16_t data_len, int16_t src_short_id){
	static message_struct 	msg;
	static string			msg_id;

	SENDER("[Sender] callback RX: 0x%02X, len=%dB\n", src_short_id, data_len);



	add_rx_msg_convertor(data, &msg);
	SENDER("[Sender] topic \"%s\"\n", msg.topic.c_str());
	SENDER("[Sender] payload substring \"%s...\"\n\n", msg.payload.substr(0, 90).c_str());


	// Za kontrolu MessageId v JSONech je zodpovedny Yoda a do Device stejnou instrukci dvakrt nepusti.
	// Vyzvednu message ID a ulozim si ho na hlidani duplucit v zasobniku instrukci
#if defined(TARGET_BYZANCE_YODAG2)
	if(get_json_msg_id(&msg, &msg_id) == 0){ // Povedl ose ziskat msg ID
		SENDER("[Sender] vymazano MSG ID #%d (%s).\n", _msg_id_list->remove(msg_id), msg_id.c_str());
	}else{
		SENDER("[Sender] MSG ID NEbylo vymazano (neni to JSON).\n");
	}
#endif
	// Predam prijatou zpravu do prijimaciho bufferu.
	add_rx_msg_helper(&msg, src_short_id);

	// Zavolam callback do byzance
	_byzance_callback_rx_finished.call(&msg);
}


// Fce je volana z PLUS vrtvy.
void Sender::sender_callback_tx_finished(uint8_t * data, uint16_t data_len, int16_t src_short_id){
	static message_struct 	msg;

	SENDER("[Sender] callback TX: 0x%02X, len=%dB\n", src_short_id, data_len);
	add_rx_msg_convertor(data, &msg);

	_byzance_callback_tx_finished.call(&msg);
}


// Fce je volana z PLUS vrtvy.
void Sender::sender_callback_overflow(uint8_t type){
	_byzance_callback_overflow.call(type);
}

// Fce je volana z PLUS vrtvy, chyby ovlivnuji err cntr daneho device. Az nabyde cntr dane hodnoty, vola se err callback ze senderu.
void Sender::sender_callback_tx_failed(uint8_t * data, uint16_t data_len, int16_t dest_short_id){
#if defined(TARGET_BYZANCE_YODAG2)
		unsigned char cnt;

		// Povazuje spodni vrstva device za mrtvy? Podle toho pridam na citaci.
		_p_dev_list->increase_timeout_cnt(dest_short_id, 2);

		// Vyctu hodnotu timeout citace.
		_p_dev_list->get_timeout_cnt(&cnt, dest_short_id);

		// Neprokrocil jsem uz hranici, kdy je device dead?
		_p_dev_list->get_timeout_cnt(&cnt, dest_short_id);
		if (cnt > SENDER_TIMEOUT_LIMIT){
			_p_dev_list->set_state(dest_short_id, DEV_STATE_DEAD);
		}else{
			_p_dev_list->set_state(dest_short_id, DEV_STATE_TIMEOUT);
		}
#endif
}

#if defined(TARGET_BYZANCE_YODAG2)
// Fce je volana z PLUS vrtvy.
void Sender::sender_callback_new_device_found(char* param){
	_byzance_callback_new_device_found.call(param);
}

// Fce je volana z PLUS vrtvy.
void Sender::sender_callback_bin_failed(uint32_t len, int16_t dest_short_id, BIN_TYPE bin_type){
	SENDER("[Sender] BIN failed.\n");
	SENDER("[Sender] len=%d, short_id=0x%03X, type=%d\n", len, dest_short_id, bin_type);
	_bin_failed = true;					// Selhalo to.
	_bin_short_id = dest_short_id;		// ID device, kde to selhalo.
}
#else
void Sender::sender_callback_connection_change(int16_t param){
	_byzance_callback_connection_change.call(param);
}

void Sender::sender_callback_binary_transfered(uint8_t value, uint32_t size){
	SENDER("********************************************\n");
	SENDER("thread SENDER\n");
	SENDER("stack size = %d\n", _thread_sender->stack_size());
	SENDER("free stack = %d\n", _thread_sender->free_stack());
	SENDER("used stack = %d\n", _thread_sender->used_stack());
	SENDER("max stack = %d\n", _thread_sender->max_stack());
	SENDER("********************************************\n");

	_byzance_callback_binary_transfered.call(value, size);
}
#endif





