#include "ByzanceClient.h"

#include "nat64_dri.h"

mqtt_connection				ByzanceClient::_connection;
mqtt_credentials			ByzanceClient::_credentials;

// pole pointeru na topicy, do kterych se budu subscribovat
char*						ByzanceClient::_topics[10];

ExtMem*						ByzanceClient::_extmem;

bool 						ByzanceClient::_client_connected;
bool 						ByzanceClient::_client_subscribed;

/*
 * Pointery na fyzickou vrstvu wifiny a ethernetu a prepinac, kterym reknu, co se ma pouzit
 */
NetworkInterface*			ByzanceClient::_itf;

Netsource_t			 		ByzanceClient::_netsource;
char*						ByzanceClient::_client_id;
MQTTSocket*					ByzanceClient::_mqttsocket;

Connection_t 		 		ByzanceClient::_client_connection;
uint32_t			 		ByzanceClient::_connection_attempts;

MQTT::Client<MQTTSocket, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>	*ByzanceClient::_client;

/*
 * Threads
 */
Thread*						ByzanceClient::_thread_connection;

/*
 * MQTT buffers
 */
MqttBuffer*					ByzanceClient::_buff_in;
MqttBuffer*					ByzanceClient::_buff_out;

/*
 * Callbacks
 */
Callback<void(uint32_t)>	ByzanceClient::_msg_thrown_callback;
Callback<void(void)>		ByzanceClient::_msg_rcvd_callback;
Callback<void(bool)>		ByzanceClient::_connection_change_callback;

void ByzanceClient::init(ExtMem* extmem, char* full_id) {

	ByzanceClient::_extmem		= extmem;

	// nalepi do _client_id fullid, napriklad 004B00393533510B34353732
	_client_id = (char*)malloc(strlen(CLIENT_PREFIX) + strlen(full_id) + 1);
	sprintf(_client_id, "%s%s", CLIENT_PREFIX, full_id);

	client_fill_topics(_client_id, _topics);

	_client_connected = false;
	_client_subscribed = false;

	_client_connection = CLIENT_CONNECTION_NORMAL;
	CLIENT_INFO("client: Loading NORMAL connection informations\n");

	_connection_attempts = 0;
	CLIENT_DEBUG("client: number of connection attempts = %d\n", _connection_attempts);
  
	// vlákno zatím vždy využilo max 1416 bytů
	// dostane přiděleny 2 KiB
	// todo: pořešit priority vláken
	ByzanceClient::_thread_connection	= new Thread(osPriorityBelowNormal1, 2048);

	ByzanceClient::_buff_in = new MqttBuffer;
	ByzanceClient::_buff_out = new MqttBuffer;
}

void ByzanceClient::init_itf(NetworkInterface* itf){
	ByzanceClient::_itf 		= itf;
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

void ByzanceClient::connect(mqtt_connection *connection, mqtt_credentials *credentials) {

	memcpy(&_connection,	connection, sizeof(mqtt_connection));
	memcpy(&_credentials,	credentials, sizeof(mqtt_credentials));

	ByzanceClient::_thread_connection->start(ByzanceClient::thread_connection);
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

	Timer t;
	t.start();

	CLIENT_DEBUG("client: sender: sending msg timer start\n");

	if(buffer->lock() == MQTT_BUFFER_OK){

		/*
		 * NEODESLANÁ ZPRÁVA
		 */
		rc = buffer->size(&buffer_size);

		while((rc==MQTT_BUFFER_OK)&&(buffer_size>0)){

			CLIENT_INFO("client: sender: outcomming message sending, t = %d\n", t.read_ms());

			// todo: tady by možná stačilo pracovat jenom s pointerem
			message_struct msg;
			buffer->pick_up_message(&msg);

			do {
				CLIENT_TRACE("client: sender: pokus o odeslani zpravy\n");

				// caused MCU freeze if client was disconnected
				// necessarry before every publish, PAHO sucks
				if(!_client->isConnected()) {
					CLIENT_ERROR("client: sender: Client is disconnected\n");
					buffer->unlock();
					return succesfull;
				}

				t.reset();
				// client yields before every send message
				_client->yield(1000);

				send_state = _client->publish(msg.topic.c_str(), (char*)msg.payload.c_str(), msg.payload.length(), MQTT::QOS0);

				// client yields after every send message
				_client->yield(1000);

				CLIENT_TRACE("client: sender: send took %d ms\n", t.read_ms());

				if(send_state){
					CLIENT_ERROR("client: sender: msg send error = %d, attempt #%d\n", send_state, send_attempt);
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

			//Thread::wait(1);

		}

		buffer->unlock();
	} else {
		CLIENT_ERROR("client: sender: lock failed\n");
		return -1;
	}

	CLIENT_DEBUG("client: sender: sending took %d ms\n", t.read_ms());

	return 0;
}

// protected:
void ByzanceClient::thread_connection() {

	int rc = 0;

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

			ByzanceClient::_mqttsocket->init(ByzanceClient::_itf);

    	}

    	if(ByzanceClient::_mqttsocket->is_connected()){

	    	/*
	    	 * CREATE CLIENT
	    	 */
			if(_client==NULL){
				CLIENT_TRACE("client: creating\n");
				_client = new MQTT::Client<MQTTSocket, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>(*ByzanceClient::_mqttsocket, 5000);
				CLIENT_TRACE("client: created\n");
			}

			/*
			 * CLIENT IS CONNECTED
			 */
			if (_client->isConnected()) {

				_client_connected = true;

				// client yields
				_client->yield(1000);

				/*
				 * SEND DATA FROM IODA
				 */
				osEvent evt = Thread::signal_wait(0, 1);
				if ((evt.value.signals & 1) && evt.status == osEventSignal){

					// flush the whole send buffer
					do{
						rc = ByzanceClient::send(_buff_out, CLIENT_NUMBER_OF_SEND_ATTEMPTS, 500);
						if(rc<0){
							CLIENT_ERROR("client: send error = %d\n", rc);
							destroy_client();
							Thread::wait(500);
						} else if (rc>0){
							CLIENT_TRACE("client: sent %d messages from IODA\n", rc);
						}

					} while (rc!=0);
				}

				/*
				 * CLIENT YIELD, kde si MQTT klient přijme a vyblije svoje věci
				 * experimentalne prodlouzen timeout, jestli to nezpusobuje Tomovi pomale odezvy
				 */
				rc = _client->yield(1000);
				if(rc){
					CLIENT_INFO("client: >>>>>>>>>  YIELD vratil rc = %d\n", rc);
				}

			} else {

				CLIENT_WARNING("client: client is disconnected\n");

				_client_connected = false;
				_client_subscribed = false;

				client_clear_buffer(_buff_in);
				client_clear_buffer(_buff_out);

				// MQTT Connect
				MQTTPacket_connectData connect_data = MQTTPacket_connectData_initializer;
				connect_data.MQTTVersion = 3;
				connect_data.clientID.cstring = _client_id;
				connect_data.username.cstring = _credentials.username;
				connect_data.password.cstring = _credentials.password;
				connect_data.keepAliveInterval = 15;

				CLIENT_INFO("client: connecting to broker\n");

				rc = _client->connect(connect_data);
				if(rc){
					CLIENT_ERROR("client: connect to broker failed (err=%d)\n", rc);
					destroy_client();
					CLIENT_TRACE("client: client is destroyed\n");
					Thread::wait(500);
				} else {
					CLIENT_INFO("client: connected to %s:%d\n", ByzanceClient::_connection.hostname, ByzanceClient::_connection.port);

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

				Thread::wait(1);

			}

		// socket disconnected
    	} else {

    		CLIENT_WARNING("client: socket is disconnected\n");

    		_client_connected = false;
    		_client_subscribed = false;

    		switch(_netsource){

    		case NETSOURCE_DISABLED:
    			// TODO: stop thread
    			break;

#if BYZANCE_SUPPORTS_ETHERNET
    		case NETSOURCE_ETHERNET:
    		{
    			/*
    			 * TRY TO CONNECT SOCKET VIA ETH HOSTNAME
    			 */
    			CLIENT_DEBUG("client: socket connecting to %s:%d, timeout=%d\n", _connection.hostname, _connection.port, 5000);
    			rc = ByzanceClient::_mqttsocket->connect((char*)_connection.hostname, _connection.port, 5000);
    			if(rc){
    				CLIENT_WARNING("client: socket connect failed (error=%d)\n", rc);
    				destroy_socket();
    			} else {
    				CLIENT_INFO("client: socket connected to %s:%d\n", ByzanceClient::_connection.hostname, ByzanceClient::_connection.port);
    			}
    			break;
    		}
#endif

#if BYZANCE_SUPPORTS_6LOWPAN
    		case NETSOURCE_6LOWPAN:
    		{
    			SocketAddress address;
    			ip_addr_t homer_ipv4;
    			if(ipaddr_aton(_connection.hostname,&homer_ipv4) == 1){		//if string was converted to  IPv4
    				char ip[16]=NAT_PREFIX;									//fill prefix
    				memcpy(&ip[12],&homer_ipv4.addr,4);						//append IPv4 to prefix
    				address.set_ip_bytes(ip, NSAPI_IPv6);					//set bytes and addr type
    				address.set_port(_connection.port);						//source port
    				ByzanceClient::_mqttsocket->bind(58543);				//fill source port
    				rc = ByzanceClient::_mqttsocket->connect(address, 5000);

    			}else{
    				//ipv4 conversion failed - try to use it as hostname
    				ByzanceClient::_mqttsocket->bind(58543);				//fill source port
    				rc = ByzanceClient::_mqttsocket->connect(_connection.hostname,_connection.port, 5000);
    			}

				if(rc){
					CLIENT_WARNING("client: socket connect failed (error=%d)\n", rc);
					destroy_socket();
				} else {
					CLIENT_INFO("client: socket connected to %s:%d\n", address.get_addr().bytes, address.get_port());
				}
        		break;
    		} // wrapper for compiler
#endif

#if BYZANCE_SUPPORTS_WIFI
    		case NETSOURCE_WIFI:
    			break;
#endif


    		default:
    			//CLIENT_INFO("client: unknown interface = %d\n", _netsource);
    			break;

    		}

    	}

    	//CLIENT_ERROR("client: **** otocilo se ****\n");
        Thread::wait(1);
    }
}

void ByzanceClient::destroy_client(){

	// todo: tady by se mohl udělat unsubscribe, pokud je _client_subscribed

	CLIENT_TRACE("client: destroy_client: start\n");
	delete(_client);
	_client = NULL;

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

			rc = _client->subscribe(_topics[cnt], MQTT::QOS1, &ByzanceClient::rcvd_packet_callback);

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
 * - a_in
 * - d_in
 * - m_in
 *
 * - debug_in
 *
 * Cut off prefix full id AAAAAAAABBBBBBBBCCCCCCCC/ (24 bytes)
 * Funkce přidá příchozí zprávu do mqtt_bufferu mezi příchozí zprávy.
 * Processing zprávy se pak dělá jindy
 */
void ByzanceClient::rcvd_packet_callback(MQTT::MessageData& md) {
	message_struct msg;
	std::size_t pos;
	string topic_tmp;

	CLIENT_INFO("client: message arrived\n");

	topic_tmp.assign((char*)md.topicName.lenstring.data, md.topicName.lenstring.len);

	// topic looks like AAAAAAAABBBBBBBBCCCCCCCC/command_in/foo

	// find first slash
	pos=topic_tmp.find("/");

	// remove prefix AAAAAAAABBBBBBBBCCCCCCCC/ and save message
	if (pos!=std::string::npos){
		msg.topic.assign(topic_tmp.substr(pos+1));
		msg.payload.assign((char*)md.message.payload, md.message.payloadlen);
		save_incomming_msg(&msg);
	}

	if(_msg_rcvd_callback){
		_msg_rcvd_callback.call();
	}
}

void ByzanceClient::save_incomming_msg(message_struct* ms){

	MqttBuffer *buff;
	uint32_t rc = 0;

	buff = _buff_in;


	CLIENT_TRACE("client: save_incomming_msg start\n");

	if(buff->lock() == MQTT_BUFFER_OK){
		// potom co se ioda připojí, tak se ještě subscribuje
		// dokud neproběhnou obě části, tak zahazuje všechny zprávy
		if(_client_subscribed && _client_connected){

			CLIENT_TRACE("client: save_incomming_msg: connected and subscribed\n");

			// add message
			rc = buff->add_message(ms);
			if(rc){
				if(_msg_thrown_callback){
					_msg_thrown_callback.call(CLIENT_ERROR_BUFFER_FULL);
				}
			} else {
				CLIENT_DEBUG("client: message added successfully\n");
			}

			/*
			// validate JSON for mid
			if(get_json_msg_id(ms, &mid)){
				CLIENT_ERROR("client: invalid JSON, throwing away\n");

				if(_msg_thrown_callback){
					_msg_thrown_callback.call(CLIENT_ERROR_INVALID);
				}

				buff->unlock();
				return;
			}

			// rc 0 -> zprava v bufferu neexistuje
			// rc 1 -> zprava existuje a nebude se znova pridavat
			rc = _ids->add(mid);
			if(rc){
				CLIENT_WARNING("client: duplicitni mid, zahazuju\n");
			} else {
				CLIENT_DEBUG("client: add state = %d, mid=%s\n", rc, mid.c_str());
			}
			*/

		} else {

			// ještě nejsem připojený nebo subscribnutý -> ignoruju příchozí zprávy
			CLIENT_ERROR("client: message thrown away (not subscribed yet)\n");

			if(_msg_thrown_callback){
				_msg_thrown_callback.call(CLIENT_ERROR_UNSUBSRIBED);
			}
		}

		buff->unlock();

	} else {
		CLIENT_ERROR("client: message thrown away (lock failed)\n");

		if(_msg_thrown_callback){
			_msg_thrown_callback.call(CLIENT_ERROR_LOCKED);
		}
	}
}

/*
 * Vrací 0, pokud se podařilo přidat zprávu k odeslání
 * jinak vrací nějaké číslo chyby
 *
 * prefix AAAAAAAABBBBBBBBCCCCCCCC/ is added automatically
 */
char ByzanceClient::send_message(message_struct* ms, uint32_t timeout){

	MqttBuffer *buff;

	if(!(_client_connected)||!(_client_subscribed)){
		CLIENT_TRACE("client: send_message: ERROR: not connected or subscribed\n");
		return -1;
	}

	CLIENT_DEBUG("client: send_message continue\n");

	string topic;

	topic.assign(_client_id);

	buff = _buff_out;

	topic += "/";

	topic+=ms->topic;

	if(buff->lock(timeout) == MQTT_BUFFER_OK){
		char rc = 0;
		ms->topic.assign(topic);
		rc = buff->add_message(ms);
		buff->unlock();
		_thread_connection->signal_set(1);
		return rc;

	} else {
		CLIENT_ERROR("client: nepodarilo se pridat msg do odesilaciho listu, timeout = %d\n", timeout);
		return MQTT_BUFFER_BUSY;
	}

	return MQTT_BUFFER_ERROR;
}

/*
 * Vrací 0, pokud je nějaká zpráva k přečtení
 * jinak vrací nějaké číslo chyby
 */
char ByzanceClient::get_message(message_struct* ms, uint32_t timeout){

	MqttBuffer *buff;

	buff = _buff_in;

	CLIENT_TRACE("client: get_message start\n");

	if(buff->lock(timeout) == MQTT_BUFFER_OK){
		// potom co se ioda připojí, tak se ještě subscribuje
		// dokud neproběhnou obě části, tak z něho nepůjdou vyndávat zprávy
		if(_client_subscribed && _client_connected){

			CLIENT_DEBUG("client: get_message: subscribed and connected\n");

			char rc;
			uint32_t buffer_size;
			rc = buff->size(&buffer_size);
			if((rc==MQTT_BUFFER_OK)&&(buffer_size>0)){
				CLIENT_INFO("client: available message\n");
				buff->pick_up_message(ms);


				buff->unlock();
				return MQTT_BUFFER_OK;
			} else {
				buff->unlock();
				return MQTT_BUFFER_EMPTY;
			}

		} else {

			buff->unlock();
			CLIENT_ERROR("client: get_message: error, not connected or subscribed\n");

			// nejsem připojený, nebo subscribnutý
			return MQTT_BUFFER_BUSY;
		}

	} else {
		CLIENT_ERROR("client: nejde cist mqtt packet\n");
		return MQTT_BUFFER_BUSY;
	}

	return MQTT_BUFFER_ERROR;
}

bool ByzanceClient::is_connected(){
	if((_client_connected)&&(_client_subscribed)){
		//CLIENT_DEBUG("client: is_connected: returning true\n");
		return 1;
	}

	//CLIENT_DEBUG("client: is_connected: returning false\n");
	return 0;
}

/*
 * Function is called when client throws some message away for some reason
 */
void ByzanceClient::attach_msg_thrown(void (*function)(uint32_t)) {
	_msg_thrown_callback = function;
}

void ByzanceClient::attach_msg_rcvd(void (*function)(void)) {
	  _msg_rcvd_callback = function;
}

void ByzanceClient::attach_connection_change(void (*function)(bool)) {
	_connection_change_callback = function;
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

Thread::State ByzanceClient::get_state(void){
	return _thread_connection->get_state();
}

osPriority ByzanceClient::get_priority(void){
	return _thread_connection->get_priority();
}
