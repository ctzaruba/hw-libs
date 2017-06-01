#include "Sender.h"
#include "ByzanceLogger.h"
//#include "MsgIdBuffer.h"


//#ifdef NEKOMPILUJ_SENDER
Thread *Sender::_thread_sender;


Sender::Sender(ExtMem * ext_mem, ByzanceSpi * byz_spi){
	_to_send_buffer = new MqttBuffer();		// Inicializace bufferu na data odesilana Senderem pryc.
	_received_buffer = new MqttBuffer();	// Inicializace bufferu na prijimana data.
	_sender_timer.start();					// Pustim si Timer pro tuto vrstvu.

	_sender_lite = new SenderLite(ext_mem, byz_spi);

	_sender_lite->attach_sender_callback_rx_finished(this, &Sender::sender_callback_rx_finished);

	_sender_lite->attach_sender_callback_tx_finished(this, &Sender::sender_callback_tx_finished);




#if defined(TARGET_BYZANCE_YODAG2)
	_msg_id_list = new MsgIdBuffer();		// Konstrukce objektu pro kontrolu vyresenych MessageId v JSONech.
#endif
};



void Sender::init(void){
	SENDER_INFO("[SEN] Init.\n");

#if defined(TARGET_BYZANCE_YODAG2)
	_thread_sender = new Thread(osPriorityNormal, 4096);
#endif
#if defined(TARGET_BYZANCE_BUSKITG2)
	_thread_sender = new Thread(osPriorityNormal, 2540);
#endif
	SENDER_TRACE("[SEN] Thread created\n");
	_thread_sender->start(this, &Sender::run);
	SENDER_TRACE("[SEN] Thread started\n");
}


osThreadId Sender::get_my_thread_id(void){
	return _thread_sender_id;
}


/**
 * State machine cele komunikace. Tato vlakno obslujuje veskerou komunikaci po sbernicich.
 * Vlakno je volano podle volby cekaci doby Thread::wait(cakaci_doba_v_ms);, po vetsinu casu vlakno spi.
 * https://developer.mbed.org/questions/4632/Keeping-a-thread-object-alive-without-sp/
 */
void Sender::run(void){
	_thread_sender_id = osThreadGetId(); 	// Zjistim a ulozim si cislo tohoto threadu.
	SENDER_INFO("[SEN] _thread_sender_id %p\n", _thread_sender_id);

	while(true){

		_sender_lite->run();
		// Zpracovavam zpravy v bufferu a postupne predam k odeslani.
		buffer_processing();
		Thread::wait(1);
	}
}


/**
 * Uzivatelska funkce pro odesilani dat pres libovolne rozhrani (RS485/433MHz).
 * Funkce odesila z Yody na Device a nebo zpet.
 * Realne je to pridani do odesilaciho bufferu. Funkce se pri problemech pokusi vlozeni opakovat a pomaha
 * si aktivnim cekanim. Z bufferu si zpravy pak sami posilaji.
 *
 * Plny topicname je ve tvaru yoda_003E00523533510B34353732/device_in/001C00084247430D20363439/datetime,
 * sem se predava pouze cast od FULL ID device - zacatek se doplni/odsekne na Yodovi.
 *
 * @param msg 		Pointer na odesilanou MQTT message (nokipiruje se do bufferu pokud se vejde).
 */
MqttBuffer_Err_TypeDef Sender::send_msg(message_struct * msg){
	static bool 	ready = true;
	uint8_t			cntr;
	uint32_t		buff_size;
	string			msg_id;


	SENDER_TRACE("[SEN] send msg\n");
	if(_to_send_buffer->lock() == MQTT_BUFFER_OK){
		// Zjisti zaplnenost bufferu.
		if((_to_send_buffer->size(&buff_size) != MQTT_BUFFER_OK)){
			SENDER_ERROR("[SEN] send_msg: buffer get size failed\n");
			_to_send_buffer->unlock();
			return MQTT_BUFFER_ERROR;
		}

		// Mam plny buffer? Dojde k preteceni bufferu. Zavolam callback do byzance, nejspis buffer overflow.
		if(buff_size == MQTT_BUFFER_CAPACITY){
			SENDER_ERROR("[SEN] send_msg: buffer full (%d/%d)\n", buff_size, MQTT_BUFFER_CAPACITY);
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

#if defined(TARGET_BYZANCE_YODAG2)
	// Vyzvednu message ID a ulozim si ho na hlidani duplucit v zasobniku instrukci.
	// Za tuto kontrolu je zodpovedny Yoda a do Device stejnou instrukci dvakrt nepusti.
	if(get_json_msg_id(msg, &msg_id) == 0){ // Povedlo se ziskat msg ID
		_msg_id_list->add(msg_id);
	}else{
		SENDER_DEBUG("[SEN] send_msg: msg ID NE-pridano - nebyl to JSON: %s\n", msg->payload.c_str());
	}
#endif
	return MQTT_BUFFER_OK;
}



// todo presunout mimo tuto tridu - nekam do spolecne tridy
#if defined(TARGET_BYZANCE_YODAG2)
uint8_t Sender::send_bin(uint32_t binary_len, int16_t short_id, BIN_TYPE binary_type){
	SENDER_TRACE("[SEN] send bin\n");

	SENDER_ERROR("[SEN] Not implemented yet.\n\n");
	return 1;

	/*ItfEnum_TypeDef		msg_itf;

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
		SENDER_ERROR("[SEN] NRF not supported.\n");
		return 2;
		//return _plus_nrf->send_bin(binary_len, short_id, binary_type);
	}
	return 1;	// Nezdarilo se.*/
}
#endif


/**
 * Funkce bere msg zpravy (MQTT zpravy, ktere Homer poslal na Device).
 * Msg zpravy (Homer <-> Device) se v Senderu nedeli na vice kousku. Nedeli je ani Plus vrstva.
 * Proto je maximalni velikost celeho posilaneho objemu dat dana hodnotou PROT_PLUS_PCKT_DATA_LEN.
 *
 */
MqttBuffer_Err_TypeDef Sender::buffer_processing(void){
	static uint32_t				buffer_filled = 0;
	static message_struct 		msg;

	static string 				device_full_id;
	static int16_t 				device_short_id;
	static bool					device_saved;
	static ItfEnum_TypeDef		msg_itf;
	static StateEnum_TypeDef	device_state;
	static string				msg_id;


	// Podivam se, jestli muzu do bufferu hrabat.
	if(_to_send_buffer->lock() != MQTT_BUFFER_OK){
		SENDER_WARNING("[SEN] buffer_processing: buffer lock failed\n");
		return MQTT_BUFFER_BUSY;
	}

	// Postupne odesilani dat z bufferu.
	if(_to_send_buffer->size(&buffer_filled) != MQTT_BUFFER_OK){
		SENDER_ERROR("[SEN] _to_send_buffer->size ERROR\n");
		_to_send_buffer->unlock();
		return MQTT_BUFFER_ERROR;
	}


	// Neni co odesilat, koncim.
	if(buffer_filled == 0){
		_to_send_buffer->unlock();
		return MQTT_BUFFER_OK;
	}

	// Vykopiruju celou zpravu - z bufferu vezmu prvni zpravu. Kdyz se vykopirovani nepovede, koncim.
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
#if defined(TARGET_BYZANCE_YODAG2)
	// Udelam kontrolu duplicit instrukci (Youtrack HW-166)
	// Vyzvednu message ID a ulozim si ho na hlidani duplucit v zasobniku instrukci
	if(get_json_msg_id(&msg, &msg_id) == 0){ // Povedlo se ziskat msg ID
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

	// Pokud vycteni interface hodilo chybu, nevim, kam zpravu poslat a zahodim ji.
	if((DevList::get_itf(&msg_itf, device_full_id.c_str()) != DEVLIST_OK)){		// || (msg_itf == ITF_ERROR)) {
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
#if defined(TARGET_BYZANCE_WRLSKITG3)
	msg_itf = ITF_LOWPAN;
	SENDER_ERROR("[SEN] WRLSKITG3 - not implemented yet.\n");
#endif
	SENDER_TRACE("[SEN] destination ITF=%s (%d)\n", msg_itf == ITF_RS485 ? "ITF_RS485" : ( msg_itf == ITF_LOWPAN ? "ITF_LOWPAN" : "ITF_ERR"), msg_itf);

// Tady mam:
// - overenou validnost zpravy
// - interface, kam to poslat.
// - celou msg


#if defined(TARGET_BYZANCE_YODAG2)
	// Useknu prefix full_id_device z topic name
	SENDER_ERROR("TOPIC puvodni: \"%s\"\n", msg.topic.c_str());
	//msg.topic.assign(msg.topic.substr(FULL_ID_LENGTH + 1, msg.topic.length() - FULL_ID_LENGTH + 1));
	//SENDER_ERROR("TOPIC novy: \"%s\"\n", msg.topic.c_str());


	// Rozhodnu, pres co se to ma poslat.
	if(msg_itf == ITF_RS485){
		MqttBuffer_Err_TypeDef pom= _sender_lite->send_msg(&msg);

		// Pokusim se to predat dolu na RS485. Kdyz je t uspesne prevzato, vymazu msg z buferu.
		if(pom == MQTT_BUFFER_OK){
			pom = _to_send_buffer->pick_up_message(&msg);	// Vymazat z bufferu
		} else {
			SENDER_WARNING("[SEN] _sender_lite->send_msg - FAILED: pom = %d\n", pom);
		}
	} else if (msg_itf == ITF_LOWPAN){
		// todo martinovy veci k LOWPANU
		SENDER_ERROR("[SEN] todo martinovy veci k LOWPANU\n");
	} else {
		_to_send_buffer->pick_up_message(&msg);	// Vymazat z bufferu
		SENDER_ERROR("[SEN] MSG with unknown interface -> delete msg\n");
	}
#endif


#if defined(TARGET_BYZANCE_BUSKITG2)
	// Necham to odeslat pres RS485.
	SENDER_ERROR("[SEN] RS485 ready -> send\n");
	// Pokusim se to predat dolu na RS485. Kdyz je t uspesne prevzato, vymazu msg z buferu.
	if(_sender_lite->send_msg(&msg) == MQTT_BUFFER_OK){
		_to_send_buffer->pick_up_message(&msg);	// Vymazat z bufferu
	}
	//SENDER("[Sender:run] RS485 busy -> sending will be repeated\n");
#endif

#if defined(TARGET_BYZANCE_WRLSKITG3)
		// todo martinovy veci k LOWPANU
#endif

	_to_send_buffer->unlock();
	return MQTT_BUFFER_OK;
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
void Sender::attach_byzance_callback_new_device_found(void (*function)(const char *)){
	_byzance_callback_new_device_found.attach(function);
}


void Sender::attach_dev_list(DevList * dev_list){
	_p_dev_list = dev_list;
}
#endif

#if defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
void Sender::attach_byzance_callback_connected(void (*function)(int16_t)){
	_byzance_callback_connection_change.attach(function);
}
void Sender::attach_byzance_callback_binary_transfered(void (*function)(const bool success, const BIN_TYPE bin_type)){
	_byzance_callback_rx_end.attach(function);
}
#endif


void Sender::attach_watchdog(Watchdog * wd){
    SENDER_TRACE("[SEN] attach_watchdog entered\n");
    if(wd != NULL){
        _wd = wd;

        return;
    }
    SENDER_ERROR("[SEN] attach_watchdog failed\n");
}


void Sender::attach_int_mem(IntMem * int_mem){
	#if defined(TARGET_BYZANCE_BUSKITG2)
		 _sender_lite->attach_int_mem(int_mem);
	#endif
}


MqttBuffer_Err_TypeDef Sender::insert_to_rx_buffer(const message_struct * msg){
	uint32_t				buff_size;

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

#if defined(TARGET_BYZANCE_YODAG2)
uint32_t Sender::get_update_status(int16_t * short_id, bool * failed) {
	if(_bin_last_interface == ITF_RS485){
		SENDER_DEBUG("[SEN] get_update_status: jsem uvnitr RS485\n\n");
		*short_id = _bin_short_id;
		*failed = _bin_failed;

		SENDER_ERROR("[SEN] Not implemented yet - get_update_status\n");

		return 17;	//_plus_rs485->get_update_status();

	/*}else if(_bin_last_interface == ITF_NRF){
		SENDER_DEBUG("[SEN] get_update_status: jsem uvnitr NRF\n\n");
		*short_id = _bin_short_id;
		*failed = _bin_failed;
		return _plus_nrf->get_update_status();*/
	}else {
		SENDER_ERROR("[SEN] get_update_status: Ani NRF, ani RS485.\n");
		return 0;
	}
}
#endif



StateEnum_TypeDef Sender::get_state(void){
	return 	_sender_lite->get_state();
}


/**
 * Fce je volana z SenderLite vrtvy - SenderLite vrtsva prenesla pole dat, reprezentujici msg.
 */
void Sender::sender_callback_rx_finished(const message_struct * msg){
	static string			msg_id;

	SENDER_TRACE("[SEN] Rx Finished - user\n");
	SENDER_INFO("[SEN] topic \"%s\"\n", msg->topic.c_str());
	SENDER_DEBUG("[SEN] payload length=%d, topic length=%d\n", msg->payload.length(), msg->topic.length());
	SENDER_DEBUG("[SEN] payload substring \"%s...\"\n\n", msg->payload.substr(0, 120).c_str());


	// Za kontrolu MessageId v JSONech je zodpovedny Yoda a do Device stejnou instrukci dvakrt nepusti.
	// Vyzvednu message ID a ulozim si ho na hlidani duplucit v zasobniku instrukci
#if defined(TARGET_BYZANCE_YODAG2)
	if(get_json_msg_id((message_struct *) msg, &msg_id) == 0){ // Povedl ose ziskat msg ID
		SENDER_INFO("[SEN] vymazano MSG ID #%d (%s).\n", _msg_id_list->remove(msg_id), msg_id.c_str());
	}else{
		SENDER_DEBUG("[SEN] MSG ID NEbylo vymazano (neni to JSON).\n");
	}
#endif
	//SENDER_ERROR("[SEN] TODO: predat msg do RX bufferu\n");

	insert_to_rx_buffer(msg);

	// Predam prijatou zpravu do prijimaciho bufferu.
	/*if(add_rx_msg_helper((message_struct *)&msg, src_short_id) == MQTT_BUFFER_OK) {
		SENDER_TRACE("[SEN] MSG pridana do Rx bufferu.\n");*/
		if(_byzance_callback_rx_finished){
			_byzance_callback_rx_finished.call(msg);	// Zavolam callback do byzance
		}
	/*}else{
		SENDER_ERROR("[SEN] MSG predavana do Rx bufferu byla odmitnuta.\n");
	}*/
}

/*void Sender::sender_callback_rx_finished(const message_struct * msg){
	if(_byzance_callback_rx_finished){
		_byzance_callback_rx_finished.call(msg);
	}
}*/



// Fce je volana z PLUS vrtvy.
/*void Sender::sender_callback_tx_finished(const uint8_t * data, const uint16_t data_len, const int16_t src_short_id){
	static message_struct 	msg;
	SENDER_TRACE("[SEN] Tx Finished - user\n");
	SENDER_DEBUG("[SEN] callback TX: 0x%02X, len=%dB\n", src_short_id, data_len);
	add_rx_msg_convertor(data, &msg);

	if(_byzance_callback_tx_finished){
		_byzance_callback_tx_finished.call(&msg);
	}
}*/
void Sender::sender_callback_tx_finished(const message_struct * msg){
	if(_byzance_callback_tx_finished){
		_byzance_callback_tx_finished.call(msg);
	}
}


// Fce je volana z PLUS vrtvy.
void Sender::sender_callback_overflow(const uint8_t type){
	SENDER_TRACE("[SEN] Overflow - user\n");
	if(_byzance_callback_overflow){
		_byzance_callback_overflow.call(type);
	}
}

// Fce je volana z PLUS vrtvy, chyby ovlivnuji err cntr daneho device. Az nabyde cntr dane hodnoty, vola se err callback ze senderu.
void Sender::sender_callback_tx_failed(const uint8_t * data, const uint16_t data_len, const int16_t dest_short_id){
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

#if defined(TARGET_BYZANCE_YODAG2)
// Fce je volana z PLUS vrtvy.
void Sender::sender_callback_new_device_found(const char* param){
	SENDER_TRACE("[SEN]    >>> NEW DEVICE FOUND (%s).\n", param);
	if(_byzance_callback_new_device_found){
		_byzance_callback_new_device_found.call(param);
	}
}

// Fce je volana z PLUS vrtvy.
void Sender::sender_bin_callback_tx_end(const bool success, const BIN_TYPE type){
	SENDER_DEBUG("[SEN] Bin callback Tx end - %s (%d)\n", success ? "success" : "fail", (uint32_t) type);
	/*	_bin_failed = true;					// Selhalo to.
	_bin_short_id = dest_short_id;		// ID device, kde to selhalo.*/
}

#endif
#if defined(TARGET_BYZANCE_WRLSKITG3) || defined(TARGET_BYZANCE_BUSKITG2)
void Sender::sender_callback_connection_change(const int16_t param){
	SENDER_TRACE("[SEN] Connection_change\n");

	if(_byzance_callback_connection_change){
		_byzance_callback_connection_change.call(param);
	}
}

void Sender::sender_bin_callback_rx_end(const bool success, const BIN_TYPE type){
	SENDER_DEBUG("[SEN] Bin callback Tx end - %s (%d)\n", success ? "success" : "fail", (uint32_t) type);

	SENDER_DEBUG("********************************************\n");
	SENDER_DEBUG("thread SENDER\n");
	SENDER_DEBUG("stack size = %d\n", _thread_sender->stack_size());
	SENDER_DEBUG("free stack = %d\n", _thread_sender->free_stack());
	SENDER_DEBUG("used stack = %d\n", _thread_sender->used_stack());
	SENDER_DEBUG("max stack = %d\n", _thread_sender->max_stack());
	SENDER_DEBUG("********************************************\n");

	if(_byzance_callback_rx_end){
		_byzance_callback_rx_end.call(success, type);
	}
}
#endif




