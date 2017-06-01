#include "SenderLite.h"
#include "ByzanceLogger.h"





SenderLite::SenderLite(ExtMem * ext_mem, ByzanceSpi * byz_spi){
#if defined(TARGET_BYZANCE_YODAG2)
	// YODA inicializace
	_driver_rs485 = new SerialPckt(Y05, Y04, 115200, Y03);		// Vytvoreni HW instance s odesli/prijmi pckt
	_base_rs485 = new ProtocolBase(_driver_rs485, ITF_RS485);	// Instance obecne vrstvy protokolu nad danou HW instanci.
	_base_rs485->set_my_short_id(SHORT_ID_YODA);
	SENDER_INFO("Base RS485 initialized.\n");

	_plus_rs485 = new ProtocolPlus(_base_rs485);
	_plus_rs485->attach_ext_mem(ext_mem);
	SENDER_INFO("Plus RS485 initialized.\n");

	_bin_last_interface = ITF_UNKNOWN;		// Pouziti pri prenosu binarky - abych vedel, na ktery itf se ptat na progress.

	_dev_man.state = DEV_MAN_POWER_UP;
	_dev_man.power_up_cntdwn.countdown_ms(DEV_MAN_POWER_UP_TIME);
#endif



#if defined(TARGET_BYZANCE_BUSKITG2)
	_driver_rs485 = new SerialPckt(PA_2, PA_3, 115200, PA_1);	// Vytvoreni HW instance s odesli/prijmi pckt
	_base_rs485 = new ProtocolBase(_driver_rs485, ITF_RS485);	// Instance obecne vrstvy protokolu nad danou HW instanci.
	_base_rs485->set_my_short_id(SHORT_ID_DEV_DEF);
	SENDER_INFO("Plus RS485 initialized.\n");

	_plus_rs485 = new ProtocolPlus(_base_rs485);
	_plus_rs485->attach_int_mem(NULL);
	SENDER_INFO("Plus RS485 initialized.\n");
#endif


#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_BUSKITG2)
	_plus_rs485->attach_public_plus_user_callback_rx_finished(this, &SenderLite::sender_lite_callback_rx_finished);
	_plus_rs485->attach_public_plus_user_callback_tx_finished(this, &SenderLite::sender_lite_callback_tx_finished);
	_plus_rs485->attach_public_plus_user_callback_tx_failed(this, &SenderLite::sender_lite_callback_tx_failed);
#endif

#if defined(TARGET_BYZANCE_YODAG2)
	_plus_rs485->attach_public_plus_enum_callback_new_device_found(this, &SenderLite::sender_callback_new_device_found);
	_plus_rs485->attach_public_plus_bin_callback_tx_end(this, &SenderLite::sender_bin_callback_tx_end);
	_plus_rs485->attach_public_plus_ping_callback_tx_finished(this, &SenderLite::ping_tx_finished);		// Nezda se byt potreba
#endif
#if defined(TARGET_BYZANCE_BUSKITG2)
	_plus_rs485->attach_public_plus_enum_callback_connection_change(this, &SenderLite::sender_callback_connection_change);
	_plus_rs485->attach_public_plus_bin_callback_rx_end(this, &SenderLite::sender_bin_callback_rx_end);
 	_plus_rs485->attach_public_plus_ping_callback_rx_finished(this, &SenderLite::ping_rx_finished);
#endif
};



void SenderLite::init(void){
	SENDER_INFO("[SEN_LT] Init.\n");
#if defined(TARGET_BYZANCE_YODAG2)
	_ping_man.cntdwn.countdown_ms(15000);
#endif

#if defined(TARGET_BYZANCE_BUSKITG2)
	_ping_man.cntdwn.countdown_ms(30000);
#endif


	/*#if defined(TARGET_BYZANCE_YODAG2)
	_ping_man.cntdwn.countdown_ms(12000);

	SENDER_INFO("[SEN_LT] _ping_man.last_tx_time=%d\n", _ping_man.last_tx_time);
#endif


#if defined(TARGET_BYZANCE_BUSKITG2)
	_ping_man.cntdwn.countdown_ms(12000);
    SENDER_INFO("[SEN_LT] _ping_man.last_rx_time=%d\n", _ping_man.last_rx_time);
#endif*/
}



/**
 * State machine cele komunikace. Tato vlakno obslujuje veskerou komunikaci po sbernicich.
 * Vlakno je volano podle volby cekaci doby Thread::wait(cakaci_doba_v_ms);, po vetsinu casu vlakno spi.
 * https://developer.mbed.org/questions/4632/Keeping-a-thread-object-alive-without-sp/
 */
void SenderLite::run(void){
	// Obsluha operaci nad DevListem
	//device_manager();

	// Odesilani a prijimani pingu.
	//ping_manager();

	// Vykonavani cinnosti samotneho protokolu.
	_plus_rs485->state_machine();
}



MqttBuffer_Err_TypeDef SenderLite::send_msg(message_struct * msg){
	static uint8_t 				result_data[MQTT_MAX_PACKET_SIZE];
	static uint16_t				result_data_len;
	static string 				device_full_id;
	static int16_t 				device_short_id;

	// Kdyz Yoda odesila na dratovy device na RS485, je treba msg pretransformovat.
	// Prevedu data z msg na pole bytu a jeho delku.
	convert_mqtt_to_protocol(result_data, &result_data_len, msg->topic.c_str(), (uint16_t)msg->topic.size(), msg->payload.c_str(), (uint16_t)msg->payload.size());


	device_full_id = msg->topic.substr(0, FULL_ID_LENGTH);

#if defined(TARGET_BYZANCE_YODAG2)
	// Budu pracovat s Devlistem. Pokud se mi ho nepodari zamknout, hlasim chybu.
	if(DevList::lock() != DEVLIST_OK){
		SENDER_ERROR("[SEN_LT] DevList::lock() failed\n");
		return MQTT_BUFFER_BUSY;
	}

	// K validnimu Full ID si najdu Short ID.
	if(DevList::get_short_id(&device_short_id, device_full_id.c_str()) != DEVLIST_OK){
		DevList::unlock();
		return MQTT_BUFFER_ERROR;
	}
	DevList::unlock();
#endif
#if defined(TARGET_BYZANCE_BUSKITG2)
	device_short_id = SHORT_ID_YODA;

#endif
	// Necham to odeslat pres RS485.
	SENDER_INFO("[SEN_LT] RS485 ready -> send\n");
	// Pro nezaporne hodnoty se vyslani podarilo a lze msg vyhodit z bufferu
	if(_plus_rs485->send_user(result_data, result_data_len, device_short_id) >= 0){
		SENDER_INFO("[SEN_LT] RS485 send succes\n");
		return MQTT_BUFFER_OK;
	}
	SENDER_WARNING("[SEN_LT] RS485 send error\n");
	return MQTT_BUFFER_ERROR;
}




//#if defined(TARGET_BYZANCE_BUSKITG2)
StateEnum_TypeDef SenderLite::get_state(void){

	return _plus_rs485->get_my_state();
}


char * SenderLite::print_state(void){
	static char string_state[25];

	switch (_plus_rs485->get_my_state()){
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
/*
int16_t Sender::get_my_short_id(void){
	return _plus_rs485->get_my_short_id();
}*/
//#endif


	void SenderLite::ping_manager(void){

#if defined(TARGET_BYZANCE_YODAG2)
		// Odesilam brodcast pingy z Yody.
		if(_ping_man.cntdwn.expired()){
			SENDER_PING_INFO("[SEN_LT][PING] Cntwn expired.\n");
			// Podarilo se odeslat ping?
			if(_plus_rs485->send_ping(147, 0) < 0){
				// Povedlo se, zacnu znova pocitat plnou periodu.
				_ping_man.cntdwn.countdown_ms(PING_MAN_TX_PERIOD);
			}else{
				// Nepovedlo, za 500ms to zkusim znova.
				_ping_man.cntdwn.countdown_ms(500);
			}
		}
#endif

#if defined(TARGET_BYZANCE_BUSKITG2)
		if(_ping_man.cntdwn.expired() && (_plus_rs485->get_my_state() != DEV_STATE_DISCONNECTED)){
			SENDER_PING_INFO("[SEN_LT][PING] Cntwn expired.\n");
			_ping_man.cntdwn.countdown_ms(PING_MAN_RX_TIMEOUT);

			// Kdyz jsem pred enuemraci, nemenim stav na disconnected.
			if(_plus_rs485->get_my_state() != DEV_STATE_UNKNOWN){
				SENDER_PING_TRACE("[SEN_LT][PING] set DEV_STATE_LOST\n");
				_plus_rs485->set_my_state(DEV_STATE_LOST);
			}else{
				SENDER_PING_TRACE("[SEN_LT][PING] device state unchanged\n");
			}
			_plus_rs485->restart_enumeration();
		}
#endif
	}



#if defined(TARGET_BYZANCE_YODAG2)
	void SenderLite::ping_tx_finished(void){
		SENDER_PING_INFO("[SEN_LT][PING] Tx Finished - ping\n\n");
	}
#endif

#if defined(TARGET_BYZANCE_BUSKITG2)
	void SenderLite::ping_rx_finished(const uint32_t address, const uint8_t index){
		SENDER_PING_TRACE("[SEN_LT][PING] Rx Finished\n");
		_ping_man.cntdwn.countdown_ms(PING_MAN_RX_TIMEOUT);
		SENDER_PING_INFO("[SEN_LT][PING] Dosel ping s adresou %p (%d), time=%d.\n", (void *) address, index, _ping_man.last_rx_time);
	}
#endif







/**
 * V teto funkci je otazka, jak se postavit k velikostem bufferu.
 * Msg zpravy (Homer <-> Device) se v Senderu nedeli na vice kousku. Nedeli je ani Plus vrstva.
 * Proto je maximalni velikost celeho posilaneho objemu dat dana hodnotou PROT_PLUS_PCKT_DATA_LEN.
 * Tato fce konvertuje ze Senderu do MQTT, coz je s buffery relativne v pohode. Horsi je to na druhou stranu.
 */
void SenderLite::add_rx_msg_convertor(const uint8_t * data, message_struct * msg){
	static char  			topic_name[MQTT_MAX_TOPIC_SIZE];
	static uint16_t			topic_name_len;
	static char  			payload[PROT_PLUS_PCKT_DATA_LEN];
	static uint16_t			payload_len;

	convert_protocol_to_mqtt(topic_name, &topic_name_len, payload, &payload_len, data, NULL);

	msg->topic.assign(topic_name, topic_name_len);
	msg->payload.assign(payload, payload_len);

	SENDER_DEBUG("[SEN_LT] add_msg_convertor: topic=%s (%dB), payload=%dB\n", msg->topic.c_str(), msg->topic.size(), msg->payload.size());
}



MqttBuffer_Err_TypeDef SenderLite::add_rx_msg_helper(message_struct * msg, int16_t device_short_id){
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
		return MQTT_BUFFER_OK;
}











void SenderLite::device_manager(void){
#if defined(TARGET_BYZANCE_YODAG2)
	static uint32_t k = 0;
	static int16_t nrf_short_id;



	/*if((k % 200) == 0){
		SENDER_DEV_MAN_INFO("[SEN_LT][DEV_MAN] A state=%d (sub_state=%d, cntr=%d, backup=%d)\n", _dev_man.state, _dev_man.sub_state, _dev_man.sub_state_cntr, _dev_man.state_backup);
	}*/
	// Device manager nejede casteji nez 1x za vterinu
	if((k % DEV_MAN_PERIOD) == 0){
		SENDER_DEV_MAN_INFO("[SEN_LT][DEV_MAN] B state=%d (cntr=%d, backup=%d)\n",_dev_man.sub_state_cntr, _dev_man.state_backup);

		switch(_dev_man.state){
			case DEV_MAN_POWER_UP:
				SENDER_DEV_MAN_INFO("[SEN_LT][DEV_MAN] DEV_MAN_POWER_UP.\n")

				/*SENDER_DEV_MAN_INFO("[SEN_LT][DEV_MAN] _radio_man.state=%d\n", _radio_man.state)
				// Pokud jeste nema vybranou adresu, ani se nepokousim poustet device manager.
				if((_radio_man.state == RADIO_MAN_POWER_UP) || (_radio_man.state == RADIO_MAN_SEARCHING) || (_radio_man.state == RADIO_MAN_FOUND)){
					SENDER_DEV_MAN_INFO("[SEN_LT][DEV_MAN] BREAK\n", _radio_man.state)
					break;
				}*/

				// I kdyby podminka vyse prosla, stejne nezacnu drive nez po urcitem case (device potrebuje cas, aby sam mohl zacit s enuemraci po startu).
				if(_dev_man.power_up_cntdwn.expired()){
					SENDER_DEV_MAN_INFO("[SEN_LT][DEV_MAN] POWER_UP -> ACTIVE.\n")
					_dev_man.state = DEV_MAN_ACTIVE;
				}
				break;

			case DEV_MAN_ACTIVE:
				bool 				saved;
				StateEnum_TypeDef	state;
				ItfEnum_TypeDef 	itf;
				int16_t				short_id;
				unsigned char		activity_cntr;
				uint8_t				len, index, rand_temp;


				// Budu pracovat s Devlistem. Pokud se mi ho nepodari zamknout, hlasim chybu.
				if(DevList::lock() != DEVLIST_OK){
					SENDER_DEV_MAN_ERROR("[SEN_LT][DEV_MAN] DevList::lock() failed\n");
					break;
				}
				SENDER_DEV_MAN_TRACE("[SEN_LT][lock] 2\n");
				len = DevList::_list->size();
				rand_temp = (len == 0) ? 0 : (rand() % len);

				//if(!(_plus_rs485->is_ready() && _plus_nrf->is_ready())){
				/*if(!(_plus_rs485->is_ready() ){
					k = DEV_MAN_PERIOD - 300;	// Po 300ms to zkusim znovu.
					SENDER_DEV_MAN_TRACE("[SEN_LT][DEV_MAN] Sbernice nejsou ready, preskakuju device manager.\n");
					SENDER_DEV_MAN_INFO("RS485 is_ready()=%s    | ",  _plus_rs485->is_ready() ? "TRUE" : "FALSE");
					_plus_rs485->print_ready();


					DevList::unlock();
					SENDER_DEV_MAN_TRACE("[SEN_LT][unlock] 2 C\n");
					break;
				}*/

				SENDER_DEV_MAN_INFO("---------------------- (%d/%d)\n", rand_temp, len);
				for (uint16_t i = 0; i < len; i++){
					index = (rand_temp + i) % len;

					// Njadu si prislusne ID, ale porad pristupuju pres index (Device muze mit NEjedinecne default ID).
					if(DevList::get_short_id_at_index(&short_id, index) != DEVLIST_OK){
						SENDER_DEV_MAN_ERROR("[SEN_LT][DEV_MAN] DevList ERROR.\n")
						DevList::unlock();
						SENDER_DEV_MAN_TRACE("[SEN_LT][unlock] 2 A\n");
						break;
					}

					// Nebudu enumerovat device, ktery pred chvili.
				/*	int32_t temp;
					if(DevList::get_cntdwn(index).expired()){
						SENDER_DEV_MAN_ERROR("[SEN_LT][DEV_MAN] DevList ERROR.\n");
						DevList::unlock();
						SENDER_DEV_MAN_TRACE("[SEN_LT][unlock] 3\n");
						break;
					}*/

					// Zkontroluju cas.
					if(DevList::get_cntdwn(index).expired() == false){
						SENDER_DEV_MAN_TRACE("[SEN_LT][DEV_MAN]now=%d, saved=%d\n", _sender_timer.read_ms(), temp);
						continue;	// CONTINUE -> Devlist necham zatim lock.
					}
					// Aktualizuju si cas.
					DevList::get_cntdwn(index).countdown_ms(3200);


					// Kontrola a inkrementace hodnoty activity cntru.
					activity_cntr = 0;
					if(DevList::get_activity_cntr_at_index(&activity_cntr, index) != DEVLIST_OK){
						SENDER_DEV_MAN_ERROR("[SEN_LT][DEV_MAN] DevList ERROR.\n");
						DevList::unlock();
						SENDER_DEV_MAN_TRACE("[SEN_LT][unlock] 4\n");
						break;
					}

					// Vynecham device, u ktereho jsem vycerpal pocet pokusu o enuemraci.
					if(activity_cntr > (DEV_LIST_ACTIVITY_CNTR)){
						continue;	// CONTINUE -> Devlist necham zatim lock.
					}


					if(DevList::is_saved_at_index(&saved, index) != DEVLIST_OK){
						SENDER_DEV_MAN_ERROR("[SEN_LT][DEV_MAN] DevList ERROR.\n")
						DevList::unlock();
						SENDER_DEV_MAN_TRACE("[SEN_LT][unlock] 5\n");
						break;
					}

					if(DevList::get_state_at_index(&state, index) != DEVLIST_OK){
						SENDER_DEV_MAN_ERROR("[SEN_LT][DEV_MAN] DevList ERROR.\n")
						DevList::unlock();
						SENDER_DEV_MAN_TRACE("[SEN_LT][unlock] 6\n");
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

					SENDER_DEV_MAN_DEBUG("[SEN_LT][DEV_MAN] index=%d: a=%d, b=%d, act_cntr=%d\n", index, a, b, activity_cntr);
					if(a || b){
						// Je toto posledni pokus?
						if(activity_cntr == (DEV_LIST_ACTIVITY_CNTR)){
							if(DevList::set_state_at_index(index, DEV_STATE_DEAD) != DEVLIST_OK){
								SENDER_DEV_MAN_ERROR("[SEN_LT][DEV_MAN] DevList ERROR.\n")
								DevList::unlock();
								SENDER_DEV_MAN_TRACE("[SEN_LT][unlock] 7\n");
								break;
							}
							continue;	// Posledni pokus, kaslu na neho a zacnu s dalsim device (CONTINUE -> Devlist necham zatim lock.)
						}

						// Inkrementuju activity cntr - ale jen zde u zarizeni, co splnuji podminky. O ostatni zarizeni se nestaram.
						activity_cntr++;
						if(DevList::set_activity_cntr_at_index(index, activity_cntr) != DEVLIST_OK){
							SENDER_DEV_MAN_ERROR("[SEN_LT][DEV_MAN] DevList ERROR.\n")
							DevList::unlock();
							SENDER_DEV_MAN_TRACE("[SEN_LT][unlock] 8\n");
							break;
						}


						// Zjistim si navic interface zarizeni.
						if(DevList::get_itf_at_index(&itf, index) != DEVLIST_OK){
							SENDER_DEV_MAN_ERROR("[SEN_LT][DEV_MAN] DevList ERROR.\n")
							DevList::unlock();
							SENDER_DEV_MAN_TRACE("[SEN_LT][unlock] 9\n");
							break;
						}
						SENDER_DEV_MAN_DEBUG("[SEN_LT][DEV_MAN] get_itf=%s.\n", itf == ITF_RS485 ? "ITF_RS485" : (itf == ITF_NRF ? "ITF_NRF" : "unknown"));

						// Podle interface rozhodnu o tom, kam prikaz poslat. Kdyz se nevi, poslu na oba.
						SENDER_DEV_MAN_DEBUG("[SEN_LT][DEV_MAN] enum_force(): 0x%03X, itf=%d, state=%d.\n", short_id, itf, state);
						if(itf == ITF_RS485){
							SENDER_DEV_MAN_INFO("----------------------\n");
							SENDER_DEV_MAN_INFO("[SEN_LT][DEV_MAN] enum_force(): ITF_RS485\n");

							// Start enumerace na dratu.
							_plus_rs485->force_enum(false, false, index);
						} else{
							SENDER_DEV_MAN_INFO("----------------------\n");
							SENDER_DEV_MAN_INFO("[SEN_LT][DEV_MAN] enum_force(): ITF_RS485 both\n");
							// Start enumerace na dratu.
							_plus_rs485->force_enum(false, false, index);
						}
						DevList::unlock();
						SENDER_DEV_MAN_TRACE("[SEN_LT][unlock] 10\n");
						break;	// V kazdem behu udelam jen jeden Device, netreba zahlcovat sbernici (ma to nizsi prioritu).
					}
				}
				DevList::unlock();
				SENDER_DEV_MAN_TRACE("[SEN_LT][unlock] 11\n");
				break;
			default:
				__NOP();
		}
	}
	k++;
#endif
}




void SenderLite::attach_sender_callback_rx_finished(void (*function)(const message_struct * msg)){
	_sender_callback_rx_finished.attach(function);
}
void SenderLite::attach_sender_callback_tx_finished(void (*function)(const message_struct * msg)){
	_sender_callback_tx_finished.attach(function);
}
void SenderLite::attach_sender_callback_overflow(void (*function)(uint8_t)){
	_sender_callback_overflow.attach(function);
}
void SenderLite::attach_sender_callback_tx_failed(void (*function)(uint8_t, message_struct *)){
	_sender_callback_tx_failed.attach(function);
}


#if defined(TARGET_BYZANCE_YODAG2)
void SenderLite::attach_sender_callback_new_device_found(void (*function)(const char *)){
	_sender_callback_new_device_found.attach(function);
}


void SenderLite::attach_dev_list(DevList * dev_list){
	_p_dev_list = dev_list;
}
#endif

#if defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
void SenderLite::attach_sender_callback_connected(void (*function)(int16_t)){
	_sender_callback_connection_change.attach(function);
}
void SenderLite::attach_byzance_callback_binary_transfered(void (*function)(const bool success, const BIN_TYPE bin_type)){
	_sender_callback_rx_end.attach(function);
}
#endif



void SenderLite::attach_int_mem(IntMem * int_mem){
#if defined(TARGET_BYZANCE_BUSKITG2)
	_plus_rs485->attach_int_mem(int_mem);
#endif
}





/**
 * Fce je volana z PLUS vrtvy - plus vrtsva prenesla pole dat, reprezentujici msg.
 */
void SenderLite::sender_lite_callback_rx_finished(const uint8_t * data, const uint16_t data_len, const int16_t src_short_id){
	static message_struct 	msg;
	static string			msg_id;

	SENDER_TRACE("[SEN_LT] Rx Finished - user\n");
	SENDER_DEBUG("[SEN_LT] callback RX: 0x%02X, len=%dB\n", src_short_id, data_len);

	add_rx_msg_convertor(data, &msg);
	SENDER_INFO("[SEN_LT] topic \"%s\"\n", msg.topic.c_str());
	SENDER_DEBUG("[SEN_LT] payload length=%d, topic length=%d\n", msg.payload.length(), msg.topic.length());
	SENDER_DEBUG("[SEN_LT] payload substring \"%s...\"\n\n", msg.payload.substr(0, 120).c_str());

	// Predam prijatou zpravu do prijimaciho bufferu.
	if(_sender_callback_rx_finished){
		_sender_callback_rx_finished.call(&msg);	// Zavolam callback do byzance
	}
}


// Fce je volana z PLUS vrtvy.
void SenderLite::sender_lite_callback_tx_finished(const uint8_t * data, const uint16_t data_len, const int16_t src_short_id){
	static message_struct 	msg;
	SENDER_TRACE("[SEN_LT] Tx Finished - user\n");
	SENDER_DEBUG("[SEN_LT] callback TX: 0x%02X, len=%dB\n", src_short_id, data_len);
	add_rx_msg_convertor(data, &msg);

	if(_sender_callback_tx_finished){
		_sender_callback_tx_finished.call(&msg);
	}

}


// Fce je volana z PLUS vrtvy.
void SenderLite::sender_lite_callback_overflow(const uint8_t type){
	SENDER_TRACE("[SEN_LT] Overflow - user\n");
	if(_sender_callback_overflow){
		_sender_callback_overflow.call(type);
	}
}

// Fce je volana z PLUS vrtvy, chyby ovlivnuji err cntr daneho device. Az nabyde cntr dane hodnoty, vola se err callback ze senderu.
void SenderLite::sender_lite_callback_tx_failed(const uint8_t * data, const uint16_t data_len, const int16_t dest_short_id){
	SENDER_TRACE("[SEN_LT] Tx Failed - user\n");
#if defined(TARGET_BYZANCE_YODAG2)
		unsigned char cnt;

		// Budu pracovat s Devlistem. Pokud se mi ho nepodari zamknout, hlasim chybu.
		if(DevList::lock() != DEVLIST_OK){
			SENDER_ERROR("[SEN_LT] DevList::lock() failed\n");
			return;
		}
		SENDER_TRACE("[SEN_LT][lock] 5\n");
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
		SENDER_TRACE("[SEN_LT][unlock] 18\n");
#endif
}



#if defined(TARGET_BYZANCE_YODAG2)
// Fce je volana z PLUS vrtvy.
void SenderLite::sender_callback_new_device_found(const char* param){
	SENDER_TRACE("[SEN_LT]    >>> NEW DEVICE FOUND (%s).\n", param);
	if(_sender_callback_new_device_found){
		_sender_callback_new_device_found.call(param);
	}
}

// Fce je volana z PLUS vrtvy.
void SenderLite::sender_bin_callback_tx_end(const bool success, const BIN_TYPE type){
	SENDER_DEBUG("[SEN_LT] Bin callback Tx end - %s (%d)\n", success ? "success" : "fail", (uint32_t) type);
}

#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
void SenderLite::sender_callback_connection_change(const int16_t param){
	SENDER_TRACE("[SEN_LT] Connection_change\n");
	if(_sender_callback_connection_change){
		_sender_callback_connection_change.call(param);
	}
}

void SenderLite::sender_bin_callback_rx_end(const bool success, const BIN_TYPE type){
	SENDER_DEBUG("[SEN_LT] Bin callback Tx end - %s (%d)\n", success ? "success" : "fail", (uint32_t) type);

	if(_sender_callback_rx_end){
		_sender_callback_rx_end.call(success, type);
	}
}
#endif





