#include "ByzanceClient.h"

REGISTER_DEBUG(Client);

mqtt_connection				ByzanceClient::_connection;
mqtt_credentials			ByzanceClient::_credentials;

// pole pointeru na topicy, do kterych se budu subscribovat
char*						ByzanceClient::_topics[10];

ExtMem*						ByzanceClient::_extmem;


client_status_t 		ByzanceClient::_connection_status;

/*
 * Pointery na fyzickou vrstvu wifiny a ethernetu a prepinac, kterym reknu, co se ma pouzit
 */
NetworkInterface*			ByzanceClient::_itf;

Netsource_t			 		ByzanceClient::_netsource;
char*						ByzanceClient::_client_id;
MQTTSocket*					ByzanceClient::_mqttsocket;

uint32_t			 		ByzanceClient::_connection_attempts;

MQTT::Client*				ByzanceClient::_client;

/*
 * Threads
 */
Thread*						ByzanceClient::_thread_connection;


/*
 * Callbacks
 */
Callback<void(uint32_t)>				ByzanceClient::_msg_thrown_callback;
Callback<void(void)>					ByzanceClient::_msg_rcvd_callback;
Callback<void(client_status_t)>		ByzanceClient::_connection_change_callback;


Mail<struct_message, BYZANCE_CLIENT_SEND_MAIL_SIZE> 	ByzanceClient::_send_mail;
Semaphore 					ByzanceClient::_send_sem(BYZANCE_CLIENT_SEND_MAIL_SIZE);
Mail<struct_message, BYZANCE_CLIENT_RECV_MAIL_SIZE> ByzanceClient::_recv_mail;
//Mutex						ByzanceClient::_lock;

bool						ByzanceClient::_connection_active;

void ByzanceClient::init(ExtMem* extmem, char* full_id) {

	ByzanceClient::_extmem		= extmem;

	// nalepi do _client_id fullid, napriklad 004B00393533510B34353732
	_client_id = (char*)malloc(strlen(CLIENT_PREFIX) + strlen(full_id) + 1);
	sprintf(_client_id, "%s%s", CLIENT_PREFIX, full_id);

	client_fill_topics(_client_id, _topics);

	_connection_status = CLIENT_CONNECTION_STATUS_DISCONNECTED;

	_connection_attempts = 0;
	__DEBUG("number of connection attempts = %d\n", _connection_attempts);

	// vlákno zatím vždy využilo max 1416 bytů
	// dostane přiděleny 2 KiB
	// todo: pořešit priority vláken
	ByzanceClient::_thread_connection	= new Thread(osPriorityBelowNormal1, 2048,NULL,"ByzanceClient");

	//ByzanceClient::_mqttsocket->attach_changed(&socket_changed);

	_connection_active = false;

	ByzanceClient::_thread_connection->start(ByzanceClient::thread_connection);

}

void ByzanceClient::init_itf(NetworkInterface* itf){
	ByzanceClient::_itf 		= itf;
}
void ByzanceClient::set_netsource(Netsource_t source){
	ByzanceClient::_netsource	= source;
}

void ByzanceClient::connect(mqtt_connection *connection, mqtt_credentials *credentials) {

	__TRACE("start\n");

	memcpy(&_connection,	connection, sizeof(mqtt_connection));
	memcpy(&_credentials,	credentials, sizeof(mqtt_credentials));

	if(_connection_status != CLIENT_CONNECTION_STATUS_CONNECTING){
		_connection_status = CLIENT_CONNECTION_STATUS_CONNECTING;

		if(_connection_change_callback){
			_connection_change_callback(_connection_status);
		}
	}

	_connection_active = true;

	__TRACE("end\n");
}

void ByzanceClient::disconnect() {

	__TRACE("start\n");

	destroy_client();

	_connection_active = false;

	__TRACE("end\n");
}

void ByzanceClient::stop() {

	__TRACE("start\n");

	ByzanceClient::_thread_connection->terminate();
	destroy_client();

	__TRACE("end\n");
}

// protected:
void ByzanceClient::thread_connection() {

	int rc = 0;

	__TRACE("pustilo se vlakno\n");

    /*
     * MQTT THREAD WHILE
     */
    while(true) {

    	if(!_connection_active){

    		__TRACE("thread active but connection not enabled\n");

    		ThisThread::sleep_for(100);
    		continue;
    	}

    	/*
    	 * CREATE SOCKET
    	 */
    	if(ByzanceClient::_mqttsocket==NULL){

			if(_connection_status != CLIENT_CONNECTION_STATUS_CONNECTING){
				_connection_status = CLIENT_CONNECTION_STATUS_CONNECTING;

				if(_connection_change_callback){
					_connection_change_callback(_connection_status);
				}
			}

    		__TRACE("vytvarim mqtt socket\n");
			ByzanceClient::_mqttsocket = new MQTTSocket();

			ByzanceClient::_mqttsocket->init(ByzanceClient::_itf);

    	}

    	if(ByzanceClient::_mqttsocket->is_connected()){

	    	/*
	    	 * CREATE CLIENT
	    	 */
			if(_client==NULL){
				__TRACE("creating\n");
				_client = new MQTT::Client(*ByzanceClient::_mqttsocket, 5000);
				__TRACE("created\n");
			}

			/*
			 * CLIENT IS CONNECTED
			 */
			if (_client->isConnected()) {

				osEvent evt;

				/*
				// wait for signal
				evt = Thread::signal_wait(0, 1000);

				if(evt.status == osEventSignal){
					__ERROR("signal\n");
				} else {
					__ERROR("hovno hovno zlata rybko\n");
				}

				__ERROR("signals = %d\n", evt.value.signals);

				//ThisThread::flags_wait_any(CLIENT_SIGNAL_INCOMING_MSG);
				 */

				evt = _send_mail.get(0);		//get mail without waiting
				while(evt.status == osEventMail) {	//while mail is present
					__TRACE("incoming mail\n");
					struct_message *ms = (struct_message*)evt.value.p;
					//publish message
					rc = _client->publish(ms->topic.c_str(), (char*)ms->payload.c_str(), ms->payload.length());
					ms->~struct_message();	//call destructor
					_send_mail.free(ms);		//free mailbox
					_send_sem.release();	//release semaphore
					__TRACE("publish returned %d\n", rc);
					if(rc){
						connection_failed(CLIENT_CONNECTION_STATUS_FAILED);
						__ERROR("publish error %d\n", rc);
						break;
					}
					evt = _send_mail.get(0);		//fill event to check if other mail is available
				}

				/*
				 * CLIENT YIELD, kde si MQTT klient přijme a vyblije svoje věci
				 * experimentalne prodlouzen timeout, jestli to nezpusobuje Tomovi pomale odezvy
				 */
				if(_client != NULL){
					rc = _client->yield(3000);
					if(rc){
						__INFO(">>>>>>>>>  YIELD vratil rc = %d\n", rc);

						connection_failed(CLIENT_CONNECTION_STATUS_FAILED);
					}
				}

				//ThisThread::sleep_for(1);

			} else {

				__WARNING("client is disconnected\n");


				// MQTT Connect
				MQTTPacket_connectData connect_data = MQTTPacket_connectData_initializer;
				connect_data.MQTTVersion = 3;
				connect_data.clientID.cstring = _client_id;
				connect_data.username.cstring = _credentials.username;
				connect_data.password.cstring = _credentials.password;
				connect_data.keepAliveInterval = 15;

				__INFO("connecting to broker\n");

				rc = _client->connect(connect_data);
				if(rc){

					if(rc==5){
						__ERROR("connection refused by broker (credentials), rc=%d\n", rc);
						connection_failed(CLIENT_CONNECTION_STATUS_REFUSED);

					} else {
						__ERROR("connect to broker failed (err=%d)\n", rc);
						connection_failed(CLIENT_CONNECTION_STATUS_FAILED);
					}
					__TRACE("client is destroyed\n");
					ThisThread::sleep_for(500);
				} else {
					__INFO("connected to %s:%d\n", ByzanceClient::_connection.hostname, ByzanceClient::_connection.port);

					//_client_connected = true;

					if(_connection_status != CLIENT_CONNECTION_STATUS_CONNECTED){
						_connection_status = CLIENT_CONNECTION_STATUS_CONNECTED;

						if(_connection_change_callback){
							_connection_change_callback(_connection_status);
						}
					}

					/*
					 * MQTT SUBSCRIBE
					 */
					rc = ByzanceClient::subscribe_all(CLIENT_NUMBER_OF_SEND_ATTEMPTS, 1);
					if(rc<0){
						__ERROR("subscribe failed (err=%d)\n", rc);
						connection_failed(CLIENT_CONNECTION_STATUS_FAILED);

						_connection_active = false;
					} else {
						__INFO("subscribed\n");

						//_client_subscribed = true;

						if(_connection_status != CLIENT_CONNECTION_STATUS_SUBSCRIBED){
							_connection_status = CLIENT_CONNECTION_STATUS_SUBSCRIBED;

							if(_connection_change_callback){
								_connection_change_callback(_connection_status);
							}
						}

					}
				}

				ThisThread::sleep_for(1);

			}

		// socket disconnected
    	} else {

    		__WARNING("socket is disconnected\n");

    		//_connection_status = CLIENT_CONNECTION_STATUS_DISCONNECTED;

    		switch(_netsource){

    		case NETSOURCE_DISABLED:
    			// TODO: stop thread
    			break;

#if BYZANCE_SUPPORTS_ETHERNET
    		case NETSOURCE_GSM:
    		case NETSOURCE_ETHERNET:
    		{
    			/*
    			 * TRY TO CONNECT SOCKET VIA ETH HOSTNAME
    			 */
    			__DEBUG("socket connecting to %s:%d, timeout=%d\n", _connection.hostname, _connection.port, 5000);
    			rc = ByzanceClient::_mqttsocket->connect((char*)_connection.hostname, _connection.port, 5000);
    			if(rc){
    				__WARNING("socket connect failed (error=%d)\n", rc);
    				connection_failed(CLIENT_CONNECTION_STATUS_FAILED);
    			} else {
    				__INFO("socket connected to %s:%d\n", ByzanceClient::_connection.hostname, ByzanceClient::_connection.port);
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
    				//ByzanceClient::_mqttsocket->bind(58543);				//fill source port
    				rc = ByzanceClient::_mqttsocket->connect(address, 5000);

    			}else{
    				//ipv4 conversion failed - try to use it as hostname
    				//ByzanceClient::_mqttsocket->bind(58543);				//fill source port
    				rc = ByzanceClient::_mqttsocket->connect(_connection.hostname,_connection.port, 5000);
    			}

				if(rc){
					__WARNING("socket connect failed (error=%d)\n", rc);
					connection_failed(CLIENT_CONNECTION_STATUS_FAILED);
				} else {
					__INFO("socket connected to %s:%d\n", _connection.hostname,_connection.port);
				}
        		break;
    		} // wrapper for compiler
#endif

#if BYZANCE_SUPPORTS_WIFI
    		case NETSOURCE_WIFI:
    			break;
#endif


    		default:
    			//__INFO("unknown interface = %d\n", _netsource);
    			break;

    		}

    	}

    	//__ERROR("**** otocilo se ****\n");
        ThisThread::sleep_for(1);
    }
}

void ByzanceClient::connection_failed(client_status_t status){

	__TRACE("start\n");

	_connection_active = false;

	destroy_client();

	__TRACE("client destroyed, calling callback\n");

	if(_connection_status!= status){

		_connection_status= status;

		if(_connection_change_callback){
			_connection_change_callback.call(_connection_status);
		}
	}

	__TRACE("end\n");

}

void ByzanceClient::destroy_client(){

	// todo: tady by se mohl udělat unsubscribe, pokud je _client_subscribed

	__TRACE("destroy_client: start\n");

	if(_client){
		delete(_client);
		_client = NULL;

		//_connection_status = CLIENT_CONNECTION_STATUS_DISCONNECTED;


		__TRACE("destroy_client: client destroyed\n");

		/*
		if(_connection_status!= CLIENT_CONNECTION_STATUS_DISCONNECTED){

			_connection_status= CLIENT_CONNECTION_STATUS_DISCONNECTED;

			if(_connection_change_callback){
				_connection_change_callback.call(_connection_status);
			}
		}
		*/
	}

	destroy_socket();

	//ByzanceClient::disconnect();

	__TRACE("end\n");

}

void ByzanceClient::destroy_socket(){
	__TRACE("start\n");

	if(_mqttsocket){
		delete(_mqttsocket);
		_mqttsocket = NULL;

		__TRACE("socket destroyed\n");

		ThisThread::sleep_for(500);
	}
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
		__DEBUG("subscribe to topic %s\n", _topics[cnt]);
		do{

			rc = _client->subscribe(_topics[cnt], MQTT::QOS0, &ByzanceClient::rcvd_packet_callback);

			if(rc){
				__ERROR("subscribe to topic %s failed (err=%d), attempt #%d/%d\n", _topics[cnt], rc, send_attempt, CLIENT_NUMBER_OF_SEND_ATTEMPTS);

				send_attempt++;

				if(send_attempt>=retry){
					__TRACE("subscribe failed (%s)\n", _topics[cnt]);

					// vrati se zaporna hodnota pokusu, na kterem to ztroskotalo
					// kladne hodnoty jsou "ok", zaporne jsou chybove
					return -cnt;
				}

				ThisThread::sleep_for(timeout);

			} else {
				send_attempt = 0;
			}

			ThisThread::sleep_for(1);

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
 * Funkce přidá příchozí zprávu do mailu mezi příchozí zprávy.
 * Processing zprávy se pak dělá jindy
 */
void ByzanceClient::rcvd_packet_callback(MQTT::MessageData& md) {

	if(_connection_status != CLIENT_CONNECTION_STATUS_SUBSCRIBED){
		__WARNING("message thrown - client not connected or subscribed\n");
		if(_msg_thrown_callback){
			_msg_thrown_callback.call(CLIENT_ERROR_UNSUBSRIBED);
		}
		return;
	}

	std::size_t pos;
	string topic_tmp;

	__INFO("message arrived\n");

	topic_tmp.assign((char*)md.topicName.lenstring.data, md.topicName.lenstring.len);

	// topic looks like AAAAAAAABBBBBBBBCCCCCCCC/command_in/foo

	// find first slash
	pos=topic_tmp.find("/");

	// remove prefix AAAAAAAABBBBBBBBCCCCCCCC/ and save message
	if (pos!=std::string::npos){
		void *mem = _recv_mail.alloc();
		if(mem == NULL){
			__ERROR("message thrown - mail is full\n");
			if(_msg_thrown_callback){
				_msg_thrown_callback.call(CLIENT_ERROR_BUFFER_FULL);
			}
			return;
		}
		struct_message* msg = new(mem) struct_message;	//call constructor

		msg->topic.assign(topic_tmp.substr(pos+1));
		msg->payload.assign((char*)md.message.payload, md.message.payloadlen);

		__TRACE("storing msg to mail\n");
		_recv_mail.put(msg);	//put to mail
	}

	//_client->yield(1000);

	if(_msg_rcvd_callback){
		_msg_rcvd_callback.call();
	}
}

/*
 * vymaže zprávu z přijímacího mailu
 */
void ByzanceClient::delete_incomming_msg(struct_message* ms){
	__TRACE("deleting msg from mail\n");
	ms->~struct_message();
	_recv_mail.free(ms);
}

/*
 * Vrací 0, pokud se podařilo přidat zprávu k odeslání
 * jinak vrací nějaké číslo chyby
 *
 * prefix AAAAAAAABBBBBBBBCCCCCCCC/ is added automatically
 */
int ByzanceClient::send_message(struct_message* ms, uint32_t timeout){

	if(_connection_status != CLIENT_CONNECTION_STATUS_SUBSCRIBED){
		__WARNING("not connected or subscribed yet\n");
		return -1;
	}

	__TRACE("waiting on semaphore\n");
	_send_sem.wait(timeout);		//wait on semaphore
	__TRACE("semaphore waiting done\n");
	void *mem = _send_mail.alloc();	//allocate memory
	if(mem==NULL){
		__ERROR("failed to allocate msg in buffer\n");
		return -2;
	}

	struct_message* msg = new(mem) struct_message;	//call constructor to init strings
	msg->payload = ms->payload;		//fill mail
	msg->topic = _client_id;
	msg->topic += "/";
	msg->topic+=ms->topic;
	_send_mail.put(msg);				//send mail

	/*
	_thread_connection->signal_set(CLIENT_SIGNAL_INCOMING_MSG);	//set signal
	__TRACE("signal set\n");
	*/

	return 0;
/*
	if(_lock.lock(timeout)!=osOK){
		__ERROR("mutex was not locked\n");
		return -2;
	}

	if(!(_client_connected)||!(_client_subscribed)){
		__TRACE("send_message: ERROR: not connected or subscribed\n");
		_lock.unlock();
		return -1;
	}

	__DEBUG("send_message continue\n");

	// client_id + topic
	string topic;
	topic.assign(_client_id);
	topic += "/";
	topic+=ms->topic;

	int rc = 0;
	ms->topic.assign(topic);

	rc = _client->publish(ms->topic.c_str(), (char*)ms->payload.c_str(), ms->payload.length());
	__TRACE("publish returned %d\n", rc);
	if(rc){
		__ERROR("publish error %d\n", rc);
	}

	// for some reason it must be here
	// refer to test_msgout
	// when enormous shitload of messages is sent while ping is performed
	// lwpip is disconnected

	_lock.unlock();

	ThisThread::sleep_for(1);

	return rc;
	*/
}

/*
 * Vrací pointer, pokud je nějaká zpráva k přečtení
 * jinak vrací NULL
 */
struct_message* ByzanceClient::get_message(uint32_t timeout){
	__TRACE("picking from mail\n");
	osEvent evt = _recv_mail.get(timeout);
	if(evt.status == osEventMail){
		return (struct_message*) evt.value.p;
	}
	return NULL;
}

bool ByzanceClient::is_connected(){

	if(_connection_status == CLIENT_CONNECTION_STATUS_SUBSCRIBED){

		//__DEBUG("is_connected: returning true\n");
		return 1;
	}

	//__DEBUG("is_connected: returning false\n");
	return 0;
}

void ByzanceClient::connection_status(client_status_t* status){
	*status = _connection_status;
}

/*
 * Function is called when client throws some message away for some reason
 */
void ByzanceClient::attach_msg_thrown(Callback< void(uint32_t)> function) {
	_msg_thrown_callback = function;
}

void ByzanceClient::attach_msg_rcvd(Callback< void(void)> func) {
	  _msg_rcvd_callback = func;
}

void ByzanceClient::attach_connection_change(Callback< void(client_status_t)> function) {
	_connection_change_callback = function;
}

uint32_t ByzanceClient::total_bytes_sent(){

	if(_client==NULL){
		return 0;
	}

	return _client->total_bytes_sent();
}

uint32_t ByzanceClient::total_bytes_rcvd(){

	if(_client==NULL){
		return 0;
	}

	return _client->total_bytes_rcvd();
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

/*
void ByzanceClient::socket_changed(void){
	//__ERROR("CLIENT_SOCKET_CHANGED\n");

	_thread_connection->signal_set(CLIENT_SIGNAL_SOCKET_CHANGED);
}
*/
