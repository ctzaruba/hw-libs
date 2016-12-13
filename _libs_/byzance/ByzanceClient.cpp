#if defined(TARGET_BYZANCE_YODAG2)

#include "ByzanceClient.h"

/*
 * Broker informations
 */
char	*ByzanceClient::_broker_hostname;
int		 ByzanceClient::_broker_port;
char	*ByzanceClient::_broker_username;
char	*ByzanceClient::_broker_password;

ExtMem	*ByzanceClient::_extmem;

bool ByzanceClient::_client_connected;
bool ByzanceClient::_client_subscribed;

/*
 * Pointery na fyzickou vrstvu wifiny a ethernetu a prepinac, kterym reknu, co se ma pouzit
 */
EthernetInterface   *ByzanceClient::_eth;
ESP8266             *ByzanceClient::_wifi;
Netsource_t			 ByzanceClient::_netsource;

MQTTSocket       	*ByzanceClient::_mqttsocket;

MQTT::Client<MQTTSocket, Countdown, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>	*ByzanceClient::_client;

/*
 * Threads
 */
Thread *ByzanceClient::_thread_connection;


char *ByzanceClient::_client_id;

MqttBuffer *ByzanceClient::_buffer_yoda_incomming;
MqttBuffer *ByzanceClient::_buffer_yoda_outcomming;
MqttBuffer *ByzanceClient::_buffer_device_incomming;
MqttBuffer *ByzanceClient::_buffer_device_outcomming;

Callback<void(uint32_t)> ByzanceClient::_buffer_overflow_function_pointer;

Mutex mutex_incomming_client;
Mutex mutex_outcomming_client;

void ByzanceClient::init(ExtMem* extmem, char* full_id) {

	ByzanceClient::_extmem		= extmem;

	// nalepi do _client_id "yoda_XXXXX", kdy XXXX je full id
	asprintf(&ByzanceClient::_client_id, "yoda_%s", full_id);

	_client_connected = false;
	_client_subscribed = false;

	/*
	 * Broker informations
	 */
	static char	mqtt_hostname[EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_HOSTNAME];
	static int	mqtt_port;
	static char mqtt_username[EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_USERNAME];
	static char mqtt_password[EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PASSWORD];

	_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_HOSTNAME, mqtt_hostname, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_HOSTNAME);
	_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PORT, &mqtt_port, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PORT);
	_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_USERNAME, mqtt_username, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_USERNAME);
	_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PASSWORD, mqtt_password, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PASSWORD);

	/*
	 * TODO: bylo by super informace zvalidovat
	 */

	ByzanceClient::_broker_hostname	= mqtt_hostname;
	ByzanceClient::_broker_port		= mqtt_port;
	ByzanceClient::_broker_username	= mqtt_username;
	ByzanceClient::_broker_password	= mqtt_password;

	CLIENT_INFO("client: mqtt host = %s\n", ByzanceClient::_broker_hostname);
	CLIENT_INFO("client: mqtt port = %d\n", ByzanceClient::_broker_port);
	CLIENT_INFO("client: mqtt username = %s\n", ByzanceClient::_broker_username);
	CLIENT_INFO("client: mqtt password = %s\n", ByzanceClient::_broker_password);
  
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

void ByzanceClient::run() {
	ByzanceClient::_thread_connection	->start(&ByzanceClient::thread_connection);
}

void ByzanceClient::stop() {
	ByzanceClient::_thread_connection	->terminate();
}

// return 0 - žádná zpráva se neodeslala
// return kladné číslo - kolik zpráv se odeslalo
// return záporné číslo - odesílání chcíplo
int ByzanceClient::send(uint32_t retry, uint32_t timeout) {

	if(mutex_outcomming_client.trylock()){
		uint32_t buffer_size;
		char rc;

		char send_state = 0;
		uint32_t send_attempt = 0;

		int succesfull = 0;

		/*
		 * NEODESLANÁ YODA ZPRÁVA
		 */
		rc = ByzanceClient::_buffer_yoda_outcomming->size(&buffer_size);

		while((rc==MQTT_BUFFER_OK)&&(buffer_size>0)){

			CLIENT_INFO("client: sender: yoda outcomming message sending\n");

			// todo: tady by možná stačilo pracovat jenom s pointerem
			message_struct msg;
			ByzanceClient::_buffer_yoda_outcomming->pick_up_message(&msg);

			// přidá se prefix "yoda_XXXX/"
			msg.topic="/" + msg.topic;
			msg.topic=ByzanceClient::_client_id + msg.topic;

			do {
				CLIENT_TRACE("client: sender: pokus o odeslani zpravy\n");

				/*
				if((_netsource == NETSOURCE_WIFI) & (!_wifi->mqtt_connected())){
					CLIENT_ERROR("error: sender: >>>>>>>>>> klient ma byt pripojeny a odpojil se\n");
					_client_connected = false;
					while(1){
						CLIENT_ERROR("preventivne chcipam\n");
						Thread::wait(100);
					}

				}
				*/

				send_state = ByzanceClient::_client->publish(msg.topic.c_str(), (char*)msg.payload.c_str(), msg.payload.length(), MQTT::QOS1);

				if(send_state){
					CLIENT_ERROR("client: sender: yoda msg send error = %d, attempt #%d\n", send_state, send_attempt);
					send_attempt++;

					// vyprsel pocet pokusu o odeslani
					if(send_attempt>=retry){
						CLIENT_ERROR("client: sender: send failed\n");
						mutex_outcomming_client.unlock();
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

			rc = ByzanceClient::_buffer_yoda_outcomming->size(&buffer_size);

			Thread::wait(1);

		}

		/*
		 * NEODESLANÁ DEVICE ZPRÁVA
		 */
		rc = ByzanceClient::_buffer_device_outcomming->size(&buffer_size);

		while((rc==MQTT_BUFFER_OK)&&(buffer_size>0)){
			CLIENT_INFO("client: sender: device outcomming message sending\n");

			// todo: tady by možná stačilo pracovat jenom s pointerem
			message_struct msg;
			ByzanceClient::_buffer_device_outcomming->pick_up_message(&msg);

			// přidá se prefix "yoda_XXXX/device_out/"
			msg.topic="/device_out/" + msg.topic;
			msg.topic=ByzanceClient::_client_id + msg.topic;

			do{
				CLIENT_TRACE("client: sender: pokus o odeslani zpravy\n");

				send_state = ByzanceClient::_client->publish(msg.topic.c_str(), (char*)msg.payload.c_str(), msg.payload.length(), MQTT::QOS1);

				if(send_state){
					CLIENT_ERROR("client: sender: device msg send error = %d, attempt #%d\n", send_state, send_attempt);
					send_attempt++;

					// vyprsel pocet pokusu o odeslani
					if(send_attempt>=retry){
						CLIENT_ERROR("client: sender: send failed\n");
						mutex_outcomming_client.unlock();
						return -2;
					}

					Thread::wait(timeout);

				} else {
					// pokus probehl uspesne, reset counteru
					send_attempt = 0;
					CLIENT_TRACE("client: sender: zprava odeslana\n");
				}
			} while (send_state);

			succesfull++;

			rc = ByzanceClient::_buffer_device_outcomming->size(&buffer_size);

			Thread::wait(1);
		}

		mutex_outcomming_client.unlock();

		return succesfull;

	} else {
		CLIENT_TRACE("client: sender nic neodeslal\n");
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

		// pouze pokud jsem pripojeny pres wifinu
		// a na dolni vrstve spadl mqtt socket
    	// a tato vrstva si mysli, ze socket je nahozeny
		// zareportuju to a zabiju socket
    	/*
		if((_netsource == NETSOURCE_WIFI) & (!_wifi->mqtt_connected()) & ByzanceClient::_mqttsocket->isConnected()){
			CLIENT_ERROR("error: >>>>>>>>>> klient ma byt pripojeny a odpojil se\n");
			_client_connected = false;

			CLIENT_TRACE("client: budu nicit socket\n");
			delete(ByzanceClient::_mqttsocket);
			ByzanceClient::_mqttsocket = NULL;

		}
		*/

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

    		//if((view_counter%10000)==0){
    			//CLIENT_INFO("client: socket is connected\n");
    			//view_counter = 0;
    		//}

    		//view_counter++;

	    	/*
	    	 * CREATE CLIENT
	    	 */
			if(ByzanceClient::_client==NULL){
				CLIENT_TRACE("client: creating\n");
				ByzanceClient::_client = new MQTT::Client<MQTTSocket, Countdown, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>(*ByzanceClient::_mqttsocket, 5000);
				CLIENT_TRACE("client: created\n");
			}

			if (ByzanceClient::_client->isConnected()) {

				_client_connected = true;

				/*
				if((view_counter%10000)==0){
					CLIENT_TRACE("client: is connected\n");
					view_counter = 0;
				}

				view_counter++;
				*/

				/*
				 * CLIENT YIELD, kde si MQTT klient přijme a vyblije svoje věci
				 * experimentalne prodlouzen timeout, jestli to nezpusobuje Tomovi pomale odezvy
				 */
				rc = ByzanceClient::_client->yield(200);
				if(rc){
					CLIENT_INFO("client: >>>>>>>>>  YIELD vratil rc = %d\n", rc);
				}

				rc = ByzanceClient::send(CLIENT_NUMBER_OF_SEND_ATTEMPTS, 500);
				if(rc<0){
					CLIENT_ERROR("client: send error = %d\n", rc);

					CLIENT_TRACE("client: budu nicit clienta\n");
					delete(ByzanceClient::_client);
					ByzanceClient::_client = NULL;

					CLIENT_TRACE("client: budu nicit socket\n");
					delete(ByzanceClient::_mqttsocket);
					ByzanceClient::_mqttsocket = NULL;

					_client_connected = false;
					_client_subscribed = false;

					Thread::wait(500);

				} else if (rc>0){
					CLIENT_TRACE("client: sender odeslal %d zprav\n", rc);
				}

				// docasne, aby to nespadlo po shozeni klienta
				//Thread::wait(100);

			} else {

				CLIENT_WARNING("client: client is disconnected\n");

				_client_connected = false;
				_client_subscribed = false;

				// vyprázdní buffery, protože už jsou neplatné¨
				// TODO: tady by se to nemělo jenom pokoušet zamknout, ale wait forever
				if(mutex_outcomming_client.trylock()){
					ByzanceClient::_buffer_yoda_outcomming->clear();
					ByzanceClient::_buffer_device_outcomming->clear();
					mutex_outcomming_client.unlock();
				}

				if(mutex_incomming_client.trylock()){
					ByzanceClient::_buffer_yoda_incomming->clear();
					ByzanceClient::_buffer_device_incomming->clear();
					mutex_incomming_client.unlock();
				}

				// MQTT Connect
				MQTTPacket_connectData connect_data = MQTTPacket_connectData_initializer;
				connect_data.MQTTVersion = 3;
				connect_data.clientID.cstring = ByzanceClient::_client_id;
				connect_data.username.cstring = ByzanceClient::_broker_username;
				connect_data.password.cstring = ByzanceClient::_broker_password;
				connect_data.keepAliveInterval = 15;

				CLIENT_INFO("client: connecting to broker\n");

				rc = ByzanceClient::_client->connect(connect_data);
				if(rc){

					CLIENT_ERROR("client: connect to broker failed (err=%d)\n", rc);

					// disconnect nepomaha, protoze pokud spadne Homer,
					// tak disconnect MQTT zprava nikdy neprijde Homerovi a vyhazuje chybu

					// je treba znicit instanci clienta a pod nim i instanci socketu
					// vlakno se v dalsim kole pokusi samo znovu napojit
					CLIENT_TRACE("client: budu nicit clienta\n");
					delete(ByzanceClient::_client);
					ByzanceClient::_client = NULL;

					CLIENT_TRACE("client: budu nicit socket\n");
					delete(ByzanceClient::_mqttsocket);
					ByzanceClient::_mqttsocket = NULL;

					_client_connected = false;
					_client_subscribed = false;

					CLIENT_TRACE("client: zniceno, pokracujeme\n");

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

						_client_subscribed = false;

						CLIENT_TRACE("client: budu nicit clienta\n");
						delete(ByzanceClient::_client);
						ByzanceClient::_client = NULL;

						CLIENT_TRACE("client: budu nicit socket\n");
						delete(ByzanceClient::_mqttsocket);
						ByzanceClient::_mqttsocket = NULL;

						_client_connected = false;

						Thread::wait(500);

					} else {

						CLIENT_INFO("client: subscribed\n");

						_client_subscribed = true;

						report_new_connection();
					}
				}
			}

		// socket disconnected
    	} else {

    		CLIENT_WARNING("client: 666 socket is disconnected\n");

    		_client_connected = false;
    		_client_subscribed = false;

			/*
			 * CONNECT SOCKET
			 */

			CLIENT_DEBUG("client: socket connecting to %s:%d\n", ByzanceClient::_broker_hostname, ByzanceClient::_broker_port);

			rc = ByzanceClient::_mqttsocket->connect(const_cast<char*>(ByzanceClient::_broker_hostname), ByzanceClient::_broker_port);
			if(rc){

				CLIENT_WARNING("client: 123 socket connect failed (error=%d)\n", rc);

				// pokud se nepodari pripojit socket, nepomuze disconnect a connect
				// musi se aktualni instance znicit
				// v dalsim kole vlakna se detekuje, ze instance neni vytvorena a vytvori se

				CLIENT_TRACE("client: budu nicit socket\n");
				delete(ByzanceClient::_mqttsocket);
				ByzanceClient::_mqttsocket = NULL;
				CLIENT_TRACE("client: znicil jsem socket\n");

				Thread::wait(500);

				_client_connected = false;
				_client_subscribed = false;

			} else {

				CLIENT_INFO("client: socket connected to %s:%d\n", ByzanceClient::_broker_hostname, ByzanceClient::_broker_port);
			}
    	}
    }

    Thread::wait(1);
}

// retry - kolikrat se klient pokusi o subscribe
// timeout - jaky casovy rozestup si dava mezi dalsima pokusama o subscribe
// return 0 - ok,
// return negative - error
// return positive - number of subscribed topics
int ByzanceClient::subscribe_all(uint32_t retry, uint32_t timeout){

	int succesfull = 0;
	int rc = 0;
	uint32_t send_attempt = 0;

	 /*
	 * Subscribe to DIGITAL_IN subtopic
	 */
	static char *topic_digital;
	// TODO: dynamicka alokace, kontrolovat navratovou hodnotu
	// TODO: nebo jeste lepe - spocitat si, kolik znaku bude mit retezec po sprintf a vyrobit si pole presne o teto velikosti
	asprintf(&topic_digital, "%s/digital_in/+", ByzanceClient::_client_id);
	CLIENT_DEBUG("client: subscribe to topic %s\n", topic_digital);
	do{
		rc = ByzanceClient::_client->subscribe(topic_digital, MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
		if(rc){
			CLIENT_ERROR("client: subscribe to topic %s failed (err=%d), attempt #%d/%d\n", topic_digital, rc, send_attempt, CLIENT_NUMBER_OF_SEND_ATTEMPTS);

			send_attempt++;

			if(send_attempt>=retry){
				CLIENT_TRACE("client: subscribe failed (%s)\n", topic_digital);
				return -1;
			}

			Thread::wait(timeout);

		} else {
			send_attempt = 0;
		}

		Thread::wait(1);

	} while(rc);

	succesfull++;

	/*
	 * Subscribe to ANALOG_IN subtopic
	 */
	static char *topic_analog;
	// TODO: dynamicka alokace, kontrolovat navratovou hodnotu
	// TODO: nebo jeste lepe - spocitat si, kolik znaku bude mit retezec po sprintf a vyrobit si pole presne o teto velikosti
	asprintf(&topic_analog, "%s/analog_in/+", ByzanceClient::_client_id);
	CLIENT_DEBUG("client: subscribe to topic %s\n", topic_analog);
	do{
		rc = ByzanceClient::_client->subscribe(topic_analog, MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
		if(rc){
			CLIENT_ERROR("client: subscribe to topic %s failed (err=%d), attempt #%d/%d\n", topic_analog, rc, send_attempt, CLIENT_NUMBER_OF_SEND_ATTEMPTS);

			send_attempt++;

			if(send_attempt>=retry){
				CLIENT_TRACE("client: subscribe failed (%s)\n", topic_analog);
				return -2;
			}

			Thread::wait(timeout);

		} else {
			send_attempt = 0;
		}

		Thread::wait(1);

	} while(rc);

	succesfull++;

	/*
	 * Subscribe to MESSAGE_IN subtopic
	 */
	static char* topic_message;
	// TODO: dynamicka alokace, kontrolovat navratovou hodnotu
	// TODO: nebo jeste lepe - spocitat si, kolik znaku bude mit retezec po sprintf a vyrobit si pole presne o teto velikosti
	asprintf(&topic_message, "%s/message_in/+", ByzanceClient::_client_id);
	CLIENT_DEBUG("client: subscribe to topic %s\n", topic_message);
	do{
		rc = ByzanceClient::_client->subscribe(topic_message, MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
		if(rc){
			CLIENT_ERROR("client: subscribe to topic %s failed (err=%d), attempt #%d/%d\n", topic_message, rc, send_attempt, CLIENT_NUMBER_OF_SEND_ATTEMPTS);

			send_attempt++;

			if(send_attempt>=retry){
				CLIENT_TRACE("client: subscribe failed (%s)\n", topic_message);
				return -3;
			}

			Thread::wait(timeout);

		} else {
			send_attempt = 0;
		}

		Thread::wait(1);
	} while(rc);

	succesfull++;

	/*
	 * Používají se topicy command_in a command_out.
	 * Pokud do nějakého topicu něco pošlu a jsem do něho subscribovaný, tak mi to dojde zpátky.
	 * To úplně nechci, proto se subscribuju jenom do topicu command_in (z pohledu yody)
	 * a topic command_out nesubscribuju a v příslušném místě tam jenom nasypu odpověď.
	 */

	/*
	 * Subscribe to COMMAND_IN subtopic
	 */
	static char* topic_command;
	// TODO: dynamicka alokace, kontrolovat navratovou hodnotu
	// TODO: nebo jeste lepe - spocitat si, kolik znaku bude mit retezec po sprintf a vyrobit si pole presne o teto velikosti
	asprintf(&topic_command, "%s/command_in/#", ByzanceClient::_client_id);
	CLIENT_DEBUG("client: subscribe to topic %s\n", topic_command);
	do{
		rc = ByzanceClient::_client->subscribe(topic_command, MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
		if(rc){
			CLIENT_ERROR("client: subscribe to topic %s failed (err=%d), attempt #%d/%d\n", topic_command, rc, send_attempt, CLIENT_NUMBER_OF_SEND_ATTEMPTS);

			send_attempt++;

			if(send_attempt>=retry){
				CLIENT_TRACE("client: subscribe failed (%s)\n", topic_command);
				return -4;
			}

			Thread::wait(timeout);

		} else {
			send_attempt = 0;
		}

		Thread::wait(1);

	} while(rc);

	succesfull++;

	/*
	 * Subscribe to SETTINGS_IN subtopic
	 */
	static char* topic_settings;
	// TODO: dynamicka alokace, kontrolovat navratovou hodnotu
	// TODO: nebo jeste lepe - spocitat si, kolik znaku bude mit retezec po sprintf a vyrobit si pole presne o teto velikosti
	asprintf(&topic_settings, "%s/settings_in/+", ByzanceClient::_client_id);
	CLIENT_DEBUG("client: subscribe to topic %s\n", topic_settings);
	do{
		rc = ByzanceClient::_client->subscribe(topic_settings, MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
		if(rc){
			CLIENT_ERROR("client: subscribe to topic %s failed (err=%d), attempt #%d/%d\n", topic_settings, rc, send_attempt, CLIENT_NUMBER_OF_SEND_ATTEMPTS);

			send_attempt++;

			if(send_attempt>=retry){
				CLIENT_TRACE("client: subscribe failed (%s)\n", topic_settings);
				return -5;
			}

			Thread::wait(timeout);

		} else {
			send_attempt = 0;
		}

		Thread::wait(1);

	} while(rc);

	succesfull++;

	/*
	 * Subscribe to INFO_IN subtopic
	 */
	static char* topic_info;
	// TODO: dynamicka alokace, kontrolovat navratovou hodnotu
	// TODO: nebo jeste lepe - spocitat si, kolik znaku bude mit retezec po sprintf a vyrobit si pole presne o teto velikosti
	asprintf(&topic_info, "%s/info_in/+", ByzanceClient::_client_id);
	CLIENT_DEBUG("client: subscribe to topic %s\n", topic_info);
	do{
		rc = ByzanceClient::_client->subscribe(topic_info, MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
		if(rc){
			CLIENT_ERROR("client: subscribe to topic %s failed (err=%d), attempt #%d/%d\n", topic_info, rc, send_attempt, CLIENT_NUMBER_OF_SEND_ATTEMPTS);

			send_attempt++;

			if(send_attempt>=retry){
				CLIENT_TRACE("client: subscribe failed (%s)\n", topic_info);
				return -6;
			}

			Thread::wait(timeout);

		} else {
			send_attempt = 0;
		}

		Thread::wait(1);

	} while(rc);

	succesfull++;

	/*
	 * Subscribe to DEBUG_IN subtopic
	 */
	static char* topic_debug;
	// TODO: dynamicka alokace, kontrolovat navratovou hodnotu
	// TODO: nebo jeste lepe - spocitat si, kolik znaku bude mit retezec po sprintf a vyrobit si pole presne o teto velikosti
	asprintf(&topic_debug, "%s/debug_in/#", ByzanceClient::_client_id);
	CLIENT_DEBUG("client: subscribe to topic %s\n", topic_debug);
	do{
		rc = ByzanceClient::_client->subscribe(topic_debug, MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
		if(rc){
			CLIENT_ERROR("client: subscribe to topic %s failed (err=%d), attempt #%d/%d\n", topic_debug, rc, send_attempt, CLIENT_NUMBER_OF_SEND_ATTEMPTS);

			send_attempt++;

			if(send_attempt>=retry){
				CLIENT_TRACE("client: subscribe failed (%s)\n", topic_debug);
				return -7;
			}

			Thread::wait(timeout);

		} else {
			send_attempt = 0;
		}

		Thread::wait(1);

	} while(rc);

	succesfull++;

	/*
	 * Subscribe to DEVICE_IN subtopic
	 */
	static char* topic_device;
	// TODO: dynamicka alokace, kontrolovat navratovou hodnotu
	// TODO: nebo jeste lepe - spocitat si, kolik znaku bude mit retezec po sprintf a vyrobit si pole presne o teto velikosti
	asprintf(&topic_device, "%s/device_in/#", ByzanceClient::_client_id);
	CLIENT_DEBUG("client: subscribe to topic %s\n", topic_device);
	do{
		rc = ByzanceClient::_client->subscribe(topic_device, MQTT::QOS1, &ByzanceClient::mqtt_packet_device);
		if(rc){
			CLIENT_ERROR("client: subscribe to topic %s failed (err=%d), attempt #%d/%d\n", topic_device, rc, send_attempt, CLIENT_NUMBER_OF_SEND_ATTEMPTS);

			send_attempt++;

			if(send_attempt>=retry){
				CLIENT_TRACE("client: subscribe failed (%s)\n", topic_device);
				return -8;
			}

			Thread::wait(timeout);

		} else {
			send_attempt = 0;
		}

		Thread::wait(1);

	} while(rc);

	succesfull++;

	return succesfull;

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

	if(mutex_incomming_client.trylock()){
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
					_buffer_overflow_function_pointer.call(rc);
				} else {
					CLIENT_INFO("client: device message added successfully\n");
				}
			}

		} else {

			_buffer_overflow_function_pointer.call(4321);

			// ještě nejsem připojený nebo subscribnutý -> ignoruju příchozí zprávy
			CLIENT_INFO("client: yoda message ignoring\n");
		}

		mutex_incomming_client.unlock();

	} else {
		CLIENT_ERROR("client: zahazuju yoda mqtt packet\n");
	}
}

/*
 * Do tohoto callbacku budou chodit vsechny zpravy z topicu
 * yoda_xxxx/device_in/device_address, které pošle HOMER
 */
void ByzanceClient::mqtt_packet_device(MQTT::MessageData& md) {

	if(mutex_incomming_client.trylock()){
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
				rc = ByzanceClient::_buffer_device_incomming->add_message(&msg);
				if(rc){
					_buffer_overflow_function_pointer.call(rc);
				} else {
					CLIENT_DEBUG("client: device message added successfully\n");
				}
			}

		} else {

			_buffer_overflow_function_pointer.call(1234);

			// ještě nejsem připojený nebo subscribnutý -> ignoruju příchozí zprávy
			CLIENT_INFO("client: device message ignoring\n");
		}

		mutex_incomming_client.unlock();

	} else {
		CLIENT_ERROR("client: zahazuju yoda mqtt packet\n");
	}
}

/*
 * Vrací 0, pokud se podařilo přidat zprávu k odeslání
 * jinak vrací nějaké číslo chyby
 */
char ByzanceClient::send_yoda_message(message_struct* ms){

	if(mutex_outcomming_client.trylock()){
		char rc;
		rc = ByzanceClient::_buffer_yoda_outcomming->add_message(ms);

		mutex_outcomming_client.unlock();

		return rc;

	} else {
		CLIENT_ERROR("client: zahazuju odchozi yoda mqtt packet\n");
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
char ByzanceClient::send_device_message(message_struct* ms){

	if(mutex_outcomming_client.trylock()){
		char rc;
		rc = ByzanceClient::_buffer_device_outcomming->add_message(ms);

		mutex_outcomming_client.unlock();

		return rc;

	} else {
		CLIENT_ERROR("client: zahazuju odchozi device mqtt packet\n");
		return MQTT_BUFFER_BUSY;
	}

	return MQTT_BUFFER_ERROR;
}

/*
 * Vrací 0, pokud je nějaká zpráva k přečtení
 * jinak vrací nějaké číslo chyby
 */
char ByzanceClient::get_yoda_message(message_struct* ms) {

	if(mutex_incomming_client.trylock()){
		// potom co se yoda připojí, tak se ještě subscribuje
		// dokud neproběhnou obě části, tak z něho nepůjdou vyndávat zprávy
		if(_client_subscribed && _client_connected){
			char rc;
			uint32_t buffer_size;

			rc = ByzanceClient::_buffer_yoda_incomming->size(&buffer_size);

			if((rc==MQTT_BUFFER_OK)&&(buffer_size>0)){
				CLIENT_INFO("client: available YODA message\n");

				ByzanceClient::_buffer_yoda_incomming->pick_up_message(ms);

				mutex_incomming_client.unlock();

				return MQTT_BUFFER_OK;

			} else {

				mutex_incomming_client.unlock();

				return MQTT_BUFFER_EMPTY;
			}

		} else {

			mutex_incomming_client.unlock();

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

	if(mutex_incomming_client.trylock()){
		// potom co se yoda připojí, tak se ještě subscribuje
		// dokud neproběhnou obě části, tak z něho nepůjdou vyndávat zprávy
		if(_client_subscribed && _client_connected){
			char rc;
			uint32_t buffer_size;

			rc = ByzanceClient::_buffer_device_incomming->size(&buffer_size);

			if((rc==MQTT_BUFFER_OK)&&(buffer_size>0)){
				CLIENT_INFO("client: available DEVICE message\n");

				ByzanceClient::_buffer_device_incomming->pick_up_message(ms);

				mutex_incomming_client.unlock();

				return MQTT_BUFFER_OK;

			} else {

				mutex_incomming_client.unlock();

				return MQTT_BUFFER_EMPTY;
			}

		} else {

			mutex_incomming_client.unlock();

			// nejsem připojený, nebo subscribnutý
			return MQTT_BUFFER_BUSY;
		}

	} else {
		CLIENT_ERROR("client: nejde cist device mqtt packet\n");
		return MQTT_BUFFER_BUSY;
	}

	return MQTT_BUFFER_ERROR;

}

void ByzanceClient::report_new_connection(){

	// vyrobí JSON s povinnýma labelama
	picojson::object json_object_outcomming;
	json_object_outcomming["type"] = picojson::value("report");
	json_object_outcomming["state"] = picojson::value("ready");

	// serializuje a odešle do brokeru
	string str = picojson::value(json_object_outcomming).serialize();

    message_struct 	msg;
    msg.topic+="report_out/state";
	msg.payload = str;

	ByzanceClient::send_yoda_message(&msg);
}

bool ByzanceClient::is_connected(){
	if((_client_connected)&&(_client_subscribed)){
		return 1;
	}

	return 0;
}

void ByzanceClient::attach_buffer_overflow(void (*function)(uint32_t)) {
	_buffer_overflow_function_pointer.attach(function);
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







