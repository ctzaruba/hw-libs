#if defined(TARGET_BYZANCE_YODAG2)

#include "ByzanceClient.h"

struct_mqtt ByzanceClient::_connection;

// pole pointeru na topicy, do kterych se budu subscribovat
char	*ByzanceClient::_topics[10];

ExtMem	*ByzanceClient::_extmem;

bool ByzanceClient::_client_connected;
bool ByzanceClient::_client_subscribed;

/*
 * Pointery na fyzickou vrstvu wifiny a ethernetu a prepinac, kterym reknu, co se ma pouzit
 */
EthernetInterface   *ByzanceClient::_eth;
ESP8266             *ByzanceClient::_wifi;
Netsource_t			 ByzanceClient::_netsource;
char 				*ByzanceClient::_client_id;
MQTTSocket       	*ByzanceClient::_mqttsocket;

Connection_t 		 ByzanceClient::_client_connection;
uint32_t			 ByzanceClient::_connection_attempts;

MQTT::Client<MQTTSocket, Countdown, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>	*ByzanceClient::_client;

/*
 * Threads
 */
Thread *ByzanceClient::_thread_connection;

/*
 * MQTT buffers
 */
MqttBuffer *ByzanceClient::_buffer_yoda_incomming;
MqttBuffer *ByzanceClient::_buffer_yoda_outcomming;
MqttBuffer *ByzanceClient::_buffer_device_incomming;
MqttBuffer *ByzanceClient::_buffer_device_outcomming;

Callback<void(uint32_t)> ByzanceClient::_buffer_overflow_callback;
Callback<void(bool)> ByzanceClient::_connection_change_callback;

void ByzanceClient::init(ExtMem* extmem, char* full_id) {

	ByzanceClient::_extmem		= extmem;

	// nalepi do _client_id prefix a fullid, napriklad yoda_004B00393533510B34353732
	ByzanceClient::_client_id = (char*)malloc(strlen(CLIENT_PREFIX) + strlen(full_id) + 1);
	sprintf(ByzanceClient::_client_id, "%s%s", CLIENT_PREFIX, full_id);

	client_fill_topics(ByzanceClient::_client_id, _topics);

	_client_connected = false;
	_client_subscribed = false;

	_client_connection = CLIENT_CONNECTION_NORMAL;
	CLIENT_INFO("client: Loading NORMAL connection informations");

	_connection_attempts = 0;
	CLIENT_DEBUG("client: number of connection attempts = %d", _connection_attempts);
  
	// vlákno zatím vždy využilo max 1416 bytů
	// dostane přiděleny 2 KiB
	// todo: pořešit priority vláken
	ByzanceClient::_thread_connection	= new Thread(osPriorityLow, 2048);

	ByzanceClient::_buffer_yoda_incomming = new MqttBuffer;
	ByzanceClient::_buffer_yoda_outcomming = new MqttBuffer;
	ByzanceClient::_buffer_device_incomming = new MqttBuffer;
	ByzanceClient::_buffer_device_outcomming = new MqttBuffer;
}

void ByzanceClient::init_eth(EthernetInterface* eth){
	ByzanceClient::_eth 		= eth;
}

void ByzanceClient::init_wifi(ESP8266* wifi){
	ByzanceClient::_wifi		= wifi;
}

void ByzanceClient::set_netsource(Netsource_t source){
	ByzanceClient::_netsource	= source;

	switch(ByzanceClient::_netsource){
		case NETSOURCE_ETHERNET:
			CLIENT_INFO("client: bude se pouzivat ETHERNET\n");
			break;
		case NETSOURCE_WIFI:
			CLIENT_INFO("client: bude se pouzivat WIFI\n");
			break;
		default:
			CLIENT_INFO("client: nezname rozhrani pro Internet\n");
	}
}

void ByzanceClient::connect(struct_mqtt *connection) {
	memcpy(&_connection, connection, sizeof(struct_mqtt));
	ByzanceClient::_thread_connection->start(&ByzanceClient::thread_connection);
}

void ByzanceClient::disconnect() {
	destroy_client();
}

void ByzanceClient::stop() {
	ByzanceClient::_thread_connection->terminate();
	destroy_client();
}

// return 0 - žádná zpráva se neodeslala
// return kladné číslo - kolik zpráv se odeslalo
// return záporné číslo - odesílání chcíplo
int ByzanceClient::send(MqttBuffer *buffer, uint32_t retry, uint32_t timeout) {

	char rc;
	uint32_t buffer_size;

	char send_state = 0;
	uint32_t send_attempt = 0;

	int succesfull = 0;

	if(buffer->lock() == MQTT_BUFFER_OK){

		/*
		 * NEODESLANÁ ZPRÁVA
		 */
		rc = buffer->size(&buffer_size);

		while((rc==MQTT_BUFFER_OK)&&(buffer_size>0)){

			CLIENT_INFO("client: sender: yoda outcomming message sending\n");

			// todo: tady by možná stačilo pracovat jenom s pointerem
			message_struct msg;
			buffer->pick_up_message(&msg);

			do {
				CLIENT_TRACE("client: sender: pokus o odeslani zpravy\n");

				send_state = ByzanceClient::_client->publish(msg.topic.c_str(), (char*)msg.payload.c_str(), msg.payload.length(), MQTT::QOS1);

				if(send_state){
					CLIENT_ERROR("client: sender: yoda msg send error = %d, attempt #%d\n", send_state, send_attempt);
					send_attempt++;

					// vyprsel pocet pokusu o odeslani
					if(send_attempt>=retry){
						CLIENT_ERROR("client: sender: send failed\n");
						buffer->unlock();
						return -1;
					}

					Thread::wait(timeout);

				} else {
					// pokus probehl uspesne, reset counteru
					send_attempt = 0;
					CLIENT_TRACE("client: sender: zprava odeslana\n");
				}

			} while (send_state);

			succesfull++;

			rc = buffer->size(&buffer_size);

			Thread::wait(1);

		}

		buffer->unlock();

	}

	return 0;
}

// protected:
void ByzanceClient::thread_connection() {

	int rc;

	CLIENT_TRACE("client: pustilo se vlakno\n");

    /*
     * MQTT THREAD WHILE
     */
    while(true) {

    	/*
    	 * CREATE SOCKET
    	 */
    	if(ByzanceClient::_mqttsocket==NULL){

    		CLIENT_TRACE("client: vytvarim mqtt socket\n");
			ByzanceClient::_mqttsocket = new MQTTSocket();

			if(ByzanceClient::_netsource == NETSOURCE_ETHERNET){
				ByzanceClient::_mqttsocket->init_eth(ByzanceClient::_eth);
			} else if (ByzanceClient::_netsource == NETSOURCE_WIFI){
				ByzanceClient::_mqttsocket->init_wifi(ByzanceClient::_wifi);
			}

			ByzanceClient::_mqttsocket->set_netsource(ByzanceClient::_netsource);

    	}

    	if((ByzanceClient::_mqttsocket->isConnected())){

	    	/*
	    	 * CREATE CLIENT
	    	 */
			if(ByzanceClient::_client==NULL){
				CLIENT_TRACE("client: creating\n");
				ByzanceClient::_client = new MQTT::Client<MQTTSocket, Countdown, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>(*ByzanceClient::_mqttsocket, 5000);
				CLIENT_TRACE("client: created\n");
			}

			/*
			 * CLIENT IS CONNECTED
			 */
			if (ByzanceClient::_client->isConnected()) {

				_client_connected = true;

				/*
				 * CLIENT YIELD, kde si MQTT klient přijme a vyblije svoje věci
				 * experimentalne prodlouzen timeout, jestli to nezpusobuje Tomovi pomale odezvy
				 */
				rc = ByzanceClient::_client->yield(30);
				if(rc){
					CLIENT_INFO("client: >>>>>>>>>  YIELD vratil rc = %d\n", rc);
				}

				/*
				 * SEND DATA FROM YODA
				 */
				rc = ByzanceClient::send(_buffer_yoda_outcomming, CLIENT_NUMBER_OF_SEND_ATTEMPTS, 500);
				if(rc<0){
					CLIENT_ERROR("client: send error = %d\n", rc);
					destroy_client();
					Thread::wait(500);
				} else if (rc>0){
					CLIENT_TRACE("client: sent %d messages from YODA\n", rc);
				}

				/*
				 * SEND DATA FROM DEVICES
				 */
				rc = ByzanceClient::send(_buffer_device_outcomming, CLIENT_NUMBER_OF_SEND_ATTEMPTS, 500);
				if(rc<0){
					CLIENT_ERROR("client: send error = %d\n", rc);
					destroy_client();
					Thread::wait(500);
				} else if (rc>0){
					CLIENT_TRACE("client: sent %d messages from devices\n", rc);
				}

			} else {

				CLIENT_WARNING("client: client is disconnected\n");

				_client_connected = false;
				_client_subscribed = false;

				client_clear_buffer(_buffer_yoda_outcomming);
				client_clear_buffer(_buffer_device_outcomming);
				client_clear_buffer(_buffer_yoda_incomming);
				client_clear_buffer(_buffer_device_incomming);

				// MQTT Connect
				MQTTPacket_connectData connect_data = MQTTPacket_connectData_initializer;
				connect_data.MQTTVersion = 3;
				connect_data.clientID.cstring = ByzanceClient::_client_id;
				connect_data.username.cstring = _connection.username;
				connect_data.password.cstring = _connection.password;
				connect_data.keepAliveInterval = 15;

				CLIENT_INFO("client: connecting to broker\n");

				rc = ByzanceClient::_client->connect(connect_data);
				if(rc){
					CLIENT_ERROR("client: connect to broker failed (err=%d)\n", rc);
					destroy_client();
					CLIENT_TRACE("client: client is destroyed\n");
					Thread::wait(500);
				} else {
					CLIENT_INFO("client: connected to %s:%d\n", ByzanceClient::_broker_hostname, ByzanceClient::_broker_port);

					_client_connected = true;

					/*
					 * MQTT SUBSCRIBE
					 */
					rc = ByzanceClient::subscribe_all(CLIENT_NUMBER_OF_SEND_ATTEMPTS, 1);
					if(rc<0){
						CLIENT_ERROR("client: subscribe failed (err=%d)\n", rc);
						destroy_client();
					} else {
						CLIENT_INFO("client: subscribed\n");
						_client_subscribed = true;
						if(_connection_change_callback){
							_connection_change_callback(true);
						}
					}
				}
			}

		// socket disconnected
    	} else {

    		CLIENT_WARNING("client: socket is disconnected\n");

    		_client_connected = false;
    		_client_subscribed = false;

			/*
			 * TRY TO CONNECT SOCKET
			 */
			CLIENT_DEBUG("client: socket connecting to %s:%d\n", _connection.hostname, _connection.port);
			rc = ByzanceClient::_mqttsocket->connect(const_cast<char*>(_connection.hostname), _connection.port);
			if(rc){
				CLIENT_WARNING("client: socket connect failed (error=%d)\n", rc);
				destroy_socket();
			} else {
				CLIENT_INFO("client: socket connected to %s:%d\n", ByzanceClient::_broker_hostname, ByzanceClient::_broker_port);
			}
    	}
    }

    Thread::wait(1);
}

void ByzanceClient::destroy_client(){

	// todo: tady by se mohl udělat unsubscribe, pokud je _client_subscribed

	CLIENT_TRACE("client: destroy_client: start\n");
	delete(ByzanceClient::_client);
	ByzanceClient::_client = NULL;

	destroy_socket();

	_client_connected = false;
	_client_subscribed = false;

	CLIENT_TRACE("client: destroy_client: client destroyed\n");

	if(_connection_change_callback){
		_connection_change_callback.call(false);
	}

	//ByzanceClient::disconnect();

}

void ByzanceClient::destroy_socket(){
	CLIENT_TRACE("client: destroy_socket: start\n");

	delete(ByzanceClient::_mqttsocket);
	ByzanceClient::_mqttsocket = NULL;

	CLIENT_TRACE("client: destroy_socket: socket destroyed\n");

	Thread::wait(500);
}

// retry - kolikrat se klient pokusi o subscribe
// timeout - jaky casovy rozestup si dava mezi dalsima pokusama o subscribe
// return 0 - ok,
// return negative - error
// return positive - number of subscribed topics
int ByzanceClient::subscribe_all(uint32_t retry, uint32_t timeout){

	int cnt = 0;
	int rc = 0;
	uint32_t send_attempt = 0;

	while(_topics[cnt]!=NULL){
		CLIENT_DEBUG("client: subscribe to topic %s\n", _topics[cnt]);
		do{

			// pokud je v topicu "/device_in/", tak se registruje jiny callback, nez pro vsechny ostatni topicy
			if(strstr(_topics[cnt], "/device_in/")!=NULL){
				rc = ByzanceClient::_client->subscribe(_topics[cnt], MQTT::QOS1, &ByzanceClient::mqtt_packet_device);
			} else {
				rc = ByzanceClient::_client->subscribe(_topics[cnt], MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
			}

			if(rc){
				CLIENT_ERROR("client: subscribe to topic %s failed (err=%d), attempt #%d/%d\n", _topics[cnt], rc, send_attempt, CLIENT_NUMBER_OF_SEND_ATTEMPTS);

				send_attempt++;

				if(send_attempt>=retry){
					CLIENT_TRACE("client: subscribe failed (%s)\n", _topics[cnt]);

					// vrati se zaporna hodnota pokusu, na kterem to ztroskotalo
					// kladne hodnoty jsou "ok", zaporne jsou chybove
					return -cnt;
				}

				Thread::wait(timeout);

			} else {
				send_attempt = 0;
			}

			Thread::wait(1);

		} while(rc);

		cnt++;

	}

	return cnt;

}

/*
 * Do tohoto callbacku skáče program automaticky z PAHO klientu, pokud něco přijde do jednoho z topiců viz níže
 *
 * - command_in
 * - settings_in
 * - info_in
 *
 * - analog_in
 * - digital_in
 * - message_in
 *
 * - debug_in
 *
 * Usekne se ze začátku prefix yoda_xxxxxxx/
 * Funkce přidá příchozí zprávu do mqtt_bufferu mezi příchozí zprávy.
 * Processing zprávy se pak dělá jindy
 */
void ByzanceClient::mqtt_packet_yoda(MQTT::MessageData& md) {

	if(_buffer_yoda_incomming->lock() == MQTT_BUFFER_OK){
		// potom co se yoda připojí, tak se ještě subscribuje
		// dokud neproběhnou obě části, tak zahazuje všechny zprávy
		if(_client_subscribed && _client_connected){

			CLIENT_INFO("client: yoda message arrived\n");

			std::size_t pos;
			string topic_pomocny;

			topic_pomocny.assign((char*)md.topicName.lenstring.data, md.topicName.lenstring.len);

			// topic vypadá jako yoda_XXXXX/command_in/blablabla

			// najde první lomítko
			pos=topic_pomocny.find("/");
			if (pos!=std::string::npos){

				// todo: tu by se asi nemusela vytvaret cela zprava, ale jenom pointer na ni
				message_struct msg;

				// usekne všechno před prvním lomítkem (včetně)
				msg.topic = topic_pomocny.substr(pos+1);
				msg.payload.assign((char*)md.message.payload, md.message.payloadlen);

				CLIENT_INFO("client: yoda message topic=%s\n", msg.topic.c_str());

				uint32_t rc;
				rc = ByzanceClient::_buffer_yoda_incomming->add_message(&msg);
				if(rc){
					if(_buffer_overflow_callback){
						_buffer_overflow_callback.call(rc);
					}
				} else {
					CLIENT_INFO("client: device message added successfully\n");
				}
			}

		} else {

			if(_buffer_overflow_callback){
				_buffer_overflow_callback.call(4321);
			}

			// ještě nejsem připojený nebo subscribnutý -> ignoruju příchozí zprávy
			CLIENT_INFO("client: yoda message ignoring\n");
		}

		_buffer_yoda_incomming->unlock();

	} else {
		CLIENT_ERROR("client: zahazuju yoda mqtt packet\n");
	}
}

/*
 * Do tohoto callbacku budou chodit vsechny zpravy z topicu
 * yoda_xxxx/device_in/device_address, které pošle HOMER
 */
void ByzanceClient::mqtt_packet_device(MQTT::MessageData& md) {

	if(_buffer_device_incomming->lock() == MQTT_BUFFER_OK){
		// potom co se yoda připojí, tak se ještě subscribuje
		// dokud neproběhnou obě části, tak zahazuje všechny zprávy
		if(_client_subscribed && _client_connected){

			CLIENT_INFO("client: device message arrived\n");

			std::size_t pos;
			string topic_pomocny;

			topic_pomocny.assign((char*)md.topicName.lenstring.data, md.topicName.lenstring.len);

			// topic vypadá jako yoda_XXXXX/device_in/XXXXXXX/command_in/blablabla

			// najde první lomítko
			pos=topic_pomocny.find("/");
			// najde druhé lomítko
			pos=topic_pomocny.find("/", pos+1);
			if (pos!=std::string::npos){

				// todo: tu by se asi nemusela vytvaret cela zprava, ale jenom pointer na ni
				message_struct msg;

				// usekne všechno před druhým lomítkem (včetně)
				msg.topic = topic_pomocny.substr(pos+1);
				msg.payload.assign((char*)md.message.payload, md.message.payloadlen);

				CLIENT_DEBUG("client: device message topic=%s\n", msg.topic.c_str());

				uint32_t rc;
				rc = _buffer_device_incomming->add_message(&msg);
				if(rc){
					if(_buffer_overflow_callback){
						_buffer_overflow_callback.call(rc);
					}
				} else {
					CLIENT_DEBUG("client: device message added successfully\n");
				}
			}

		} else {

			if(_buffer_overflow_callback){
				_buffer_overflow_callback.call(1234);
			}

			// ještě nejsem připojený nebo subscribnutý -> ignoruju příchozí zprávy
			CLIENT_INFO("client: device message ignoring\n");
		}

		_buffer_device_incomming->unlock();

	} else {
		CLIENT_ERROR("client: zahazuju yoda mqtt packet\n");
	}
}

/*
 * Vrací 0, pokud se podařilo přidat zprávu k odeslání
 * jinak vrací nějaké číslo chyby
 */
char ByzanceClient::send_yoda_message(message_struct* ms, uint32_t timeout){

	if(_buffer_yoda_outcomming->lock(timeout) == MQTT_BUFFER_OK){
		char rc;
		// add prefix "yoda_XXXX/"
		ms->topic="/" + ms->topic;
		ms->topic=ByzanceClient::_client_id + ms->topic;
		rc = _buffer_yoda_outcomming->add_message(ms);
		_buffer_yoda_outcomming->unlock();

		return rc;

	} else {
		CLIENT_ERROR("client: nepodarilo se pridat yoda msg do odesilaciho listu, timeout = %d\n", timeout);
		return MQTT_BUFFER_BUSY;
	}

	return MQTT_BUFFER_ERROR;
}

/*
 * Vrací 0, pokud se podařilo přidat zprávu k odeslání
 * jinak vrací nějaké číslo chyby
 *
 * prefix yoda_XXXX/device_out/ se přidá automaticky
 */
char ByzanceClient::send_device_message(message_struct* ms, uint32_t timeout){

	if(_buffer_device_outcomming->lock(timeout) == MQTT_BUFFER_OK){
		char rc;
		// add prefix "yoda_XXXX/device_out/"
		ms->topic="/device_out/" + ms->topic;
		ms->topic=ByzanceClient::_client_id + ms->topic;
		rc = _buffer_device_outcomming->add_message(ms);
		_buffer_device_outcomming->unlock();

		return rc;
	} else {
		CLIENT_ERROR("client: nepodarilo se pridat device msg do odesilaciho listu, timeout = %d\n", timeout);
		return MQTT_BUFFER_BUSY;
	}

	return MQTT_BUFFER_ERROR;
}

#ifdef NOT_IMPLEMENTED_YET
/*
 * Vrací 0, pokud se podařilo přidat zprávu k odeslání
 * jinak vrací nějaké číslo chyby
 *
 * prefix yoda_XXXX/device_out/ se přidá automaticky
 */
char ByzanceClient::send_message(DevType_t dev, message_struct* ms, uint32_t timeout){

	MqttBuffer *buff;
	string topic;

	if(dev==DEVTYPE_YODA){
		buff = _buffer_yoda_outcomming;
		topic += "/";
	} else if(dev==DEVTYPE_DEVICE){
		buff = _buffer_device_outcomming;
		topic +="/device_out/";
	} else {
		return -1;
	}

	topic += ByzanceClient::_client_id;

	if(buff->lock(timeout) == MQTT_BUFFER_OK){
		char rc;
		ms->topic.assign(topic);
		rc = buff->add_message(ms);
		buff->unlock();

		return rc;

	} else {
		CLIENT_ERROR("client: nepodarilo se pridat device msg do odesilaciho listu, timeout = %d\n", timeout);
		return MQTT_BUFFER_BUSY;
	}

	return MQTT_BUFFER_ERROR;
}
#endif

/*
 * Vrací 0, pokud je nějaká zpráva k přečtení
 * jinak vrací nějaké číslo chyby
 */
char ByzanceClient::get_yoda_message(message_struct* ms) {

	CLIENT_INFO("client: requesting yoda message\n");

	if(_buffer_yoda_incomming->lock() == MQTT_BUFFER_OK){
		// potom co se yoda připojí, tak se ještě subscribuje
		// dokud neproběhnou obě části, tak z něho nepůjdou vyndávat zprávy
		if(_client_subscribed && _client_connected){
			char rc;
			uint32_t buffer_size;

			rc = _buffer_yoda_incomming->size(&buffer_size);
			if((rc==MQTT_BUFFER_OK)&&(buffer_size>0)){
				CLIENT_INFO("client: available YODA message\n");
				_buffer_yoda_incomming->pick_up_message(ms);
				_buffer_yoda_incomming->unlock();
				return MQTT_BUFFER_OK;
			} else {
				_buffer_yoda_incomming->unlock();
				return MQTT_BUFFER_EMPTY;
			}

		} else {
			_buffer_yoda_incomming->unlock();
			// nejsem připojený, nebo subscribnutý
			return MQTT_BUFFER_BUSY;
		}

	} else {
		CLIENT_ERROR("client: nejde cist yoda mqtt packet\n");
		return MQTT_BUFFER_BUSY;
	}

	return MQTT_BUFFER_ERROR;
}

/*
 * Vrací 0, pokud je nějaká zpráva k přečtení
 * jinak vrací nějaké číslo chyby
 *
 * prefix yoda_XXXX/device_out/ je už odstraněný
 */
char ByzanceClient::get_device_message(message_struct* ms) {

	CLIENT_INFO("client: requesting device message\n");

	if(_buffer_device_incomming->lock() == MQTT_BUFFER_OK){
		// potom co se yoda připojí, tak se ještě subscribuje
		// dokud neproběhnou obě části, tak z něho nepůjdou vyndávat zprávy
		if(_client_subscribed && _client_connected){

			char rc;
			uint32_t buffer_size;
			rc = _buffer_device_incomming->size(&buffer_size);
			if((rc==MQTT_BUFFER_OK)&&(buffer_size>0)){
				CLIENT_INFO("client: available DEVICE message\n");
				_buffer_device_incomming->pick_up_message(ms);
				_buffer_device_incomming->unlock();
				return MQTT_BUFFER_OK;
			} else {
				_buffer_device_incomming->unlock();
				return MQTT_BUFFER_EMPTY;
			}
		} else {
			_buffer_device_incomming->unlock();
			// nejsem připojený, nebo subscribnutý
			return MQTT_BUFFER_BUSY;
		}

	} else {
		CLIENT_ERROR("client: nejde cist device mqtt packet\n");
		return MQTT_BUFFER_BUSY;
	}

	return MQTT_BUFFER_ERROR;

}

bool ByzanceClient::is_connected(){
	if((_client_connected)&&(_client_subscribed)){
		return 1;
	}

	return 0;
}

void ByzanceClient::attach_buffer_overflow(void (*function)(uint32_t)) {
	_buffer_overflow_callback.attach(function);
}

void ByzanceClient::attach_connection_change(void (*function)(bool)) {
	_connection_change_callback.attach(function);
}

uint32_t ByzanceClient::get_stack_size(void) {
	return _thread_connection->stack_size();
}

uint32_t ByzanceClient::get_free_stack(void) {
	return _thread_connection->free_stack();
}

uint32_t ByzanceClient::get_used_stack(void) {
	return _thread_connection->used_stack();
}

uint32_t ByzanceClient::get_max_stack(void) {
	return _thread_connection->max_stack();
}

#endif
