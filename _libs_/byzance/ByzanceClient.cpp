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

bool ByzanceClient::_connected;
bool ByzanceClient::_subscribed;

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

char *ByzanceClient::_macAddress;
char *ByzanceClient::_client_id;

MqttBuffer *ByzanceClient::_buffer_yoda_incomming;
MqttBuffer *ByzanceClient::_buffer_yoda_outcomming;
MqttBuffer *ByzanceClient::_buffer_device_incomming;
MqttBuffer *ByzanceClient::_buffer_device_outcomming;

Callback<void(uint32_t)> ByzanceClient::_buffer_overflow_function_pointer;

void ByzanceClient::init(ExtMem* extmem, char* full_id, EthernetInterface* eth) {

	ByzanceClient::_extmem		= extmem;
	ByzanceClient::_client_id	= full_id;
	ByzanceClient::_eth 		= eth;

	_connected = false;
	_subscribed = false;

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

	ByzanceLogger::info("client: mqtt host = %s\n", ByzanceClient::_broker_hostname);
	ByzanceLogger::info("client: mqtt port = %d\n", ByzanceClient::_broker_port);
	ByzanceLogger::info("client: mqtt username = %s\n", ByzanceClient::_broker_username);
	ByzanceLogger::info("client: mqtt password = %s\n", ByzanceClient::_broker_password);
  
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
			ByzanceLogger::info("client: bude se pouzivat ETHERNET\n");
			break;
		case NETSOURCE_WIFI:
			ByzanceLogger::info("client: bude se pouzivat WIFI\n");
			break;
		default:
			ByzanceLogger::info("client: nezname rozhrani pro Internet\n");
	}
}

void ByzanceClient::run() {
	ByzanceClient::_thread_connection	->start(&ByzanceClient::thread_connection);
}

void ByzanceClient::stop() {
	ByzanceClient::_thread_connection	->terminate();
}

void ByzanceClient::send() {

	uint32_t buffer_size;
	char rc;

	char send_state = 0;
	int send_attempt = 0;

	/*
	 * NEODESLANÁ YODA ZPRÁVA
	 */
	rc = ByzanceClient::_buffer_yoda_outcomming->size(&buffer_size);

	while((rc==MQTT_BUFFER_OK)&&(buffer_size>0)){

		ByzanceLogger::info("sender: yoda outcomming message sending\n");

		message_struct msg;
		ByzanceClient::_buffer_yoda_outcomming->pick_up_message(&msg);

		// přidá se prefix "yoda_XXXX/"
		msg.topic="/" + msg.topic;
		msg.topic=ByzanceClient::_client_id + msg.topic;
		msg.topic="yoda_" + msg.topic;

		do {
			send_state = ByzanceClient::_client->publish(msg.topic.c_str(), (char*)msg.payload.c_str(), msg.payload.length(), MQTT::QOS1);

			if(send_state){
				ByzanceLogger::error("sender: yoda msg send error = %d, attempt #%d\n", send_state, send_attempt);
				send_attempt++;

				// vyprsel pocet pokusu o odeslani
				if(send_attempt>=CLIENT_NUMBER_OF_SEND_ATTEMPTS){

					// je treba znicit instanci clienta a pod nim i instanci socketu
					// vlakno se v dalsim kole pokusi samo znovu napojit
					delete(ByzanceClient::_client);
					ByzanceClient::_client = NULL;

					delete(ByzanceClient::_mqttsocket);
					ByzanceClient::_mqttsocket = NULL;

					return;
				}
			} else {
				// pokus probehl uspesne, reset counteru
				send_attempt = 0;
			}
		} while (send_state);


		rc = ByzanceClient::_buffer_yoda_outcomming->size(&buffer_size);

	}

	/*
	 * NEODESLANÁ DEVICE ZPRÁVA
	 */
	rc = ByzanceClient::_buffer_device_outcomming->size(&buffer_size);

	while((rc==MQTT_BUFFER_OK)&&(buffer_size>0)){
		ByzanceLogger::info("sender: device outcomming message sending\n");

		message_struct msg;
		ByzanceClient::_buffer_device_outcomming->pick_up_message(&msg);

		// přidá se prefix "yoda_XXXX/device_out/"
		// TODO: měl by se přidat device prefix
		msg.topic="/" + msg.topic;
		msg.topic="/device_out" + msg.topic;
		msg.topic=ByzanceClient::_client_id + msg.topic;
		msg.topic="yoda_" + msg.topic;

		do{
			send_state = ByzanceClient::_client->publish(msg.topic.c_str(), (char*)msg.payload.c_str(), msg.payload.length(), MQTT::QOS1);

			if(send_state){
				ByzanceLogger::error("sender: device msg send error = %d, attempt #%d\n", send_state, send_attempt);
				send_attempt++;

				// vyprsel pocet pokusu o odeslani
				if(send_attempt>=CLIENT_NUMBER_OF_SEND_ATTEMPTS){

					// je treba znicit instanci clienta a pod nim i instanci socketu
					// vlakno se v dalsim kole pokusi samo znovu napojit
					delete(ByzanceClient::_client);
					ByzanceClient::_client = NULL;

					delete(ByzanceClient::_mqttsocket);
					ByzanceClient::_mqttsocket = NULL;

					return;
				}
			} else {
				// pokus probehl uspesne, reset counteru
				send_attempt = 0;
			}
		} while (send_state);

		rc = ByzanceClient::_buffer_device_outcomming->size(&buffer_size);
	}
}

// protected:
void ByzanceClient::thread_connection() {

	int rc;
	int rc2;

	int view_counter = 0;

    /*
     * MQTT THREAD WHILE
     */
    while(true) {

    	/*
    	 * CREATE SOCKET
    	 */
    	if(ByzanceClient::_mqttsocket==NULL){
			ByzanceClient::_mqttsocket = new MQTTSocket();

			// TODO: tady se musí předat pointery na wifinu a ethernet
			ByzanceClient::_mqttsocket->init_eth(ByzanceClient::_eth);
			ByzanceClient::_mqttsocket->init_wifi(ByzanceClient::_wifi);

			ByzanceClient::_mqttsocket->set_netsource(ByzanceClient::_netsource);


			#if ENABLE_COMMUNICATION_THREAD_MESSAGES
			ByzanceLogger::debug("client_socket: >>> created\n");
			#endif
    	}



    	if((ByzanceClient::_mqttsocket->isConnected())){

    		/*
			#if ENABLE_COMMUNICATION_THREAD_MESSAGES
			ByzanceLogger::debug("client_socket: is connected\n");
			#endif
			*/

	    	/*
	    	 * CREATE CLIENT
	    	 */
			if(ByzanceClient::_client==NULL){
				ByzanceClient::_client = new MQTT::Client<MQTTSocket, Countdown, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>(*ByzanceClient::_mqttsocket, 15000);
				#if ENABLE_COMMUNICATION_THREAD_MESSAGES
				ByzanceLogger::debug("client: created\n");
				#endif
			}

			if (ByzanceClient::_client->isConnected()) {

				#if ENABLE_COMMUNICATION_THREAD_MESSAGES
				if((view_counter%10000)==0){
					ByzanceLogger::debug("client: is connected\n");
					view_counter = 0;
				}

				view_counter++;

				#endif

				/*
				 * CLIENT YIELD, kde si MQTT klient přijme a vyblije svoje věci
				 * experimentalne prodlouzen timeout, jestli to nezpusobuje Tomovi pomale odezvy
				 */
				rc = ByzanceClient::_client->yield(20);
				ByzanceClient::send();

				// docasne, aby to nespadlo po shozeni klienta
				//Thread::wait(100);

			} else {

				#if ENABLE_COMMUNICATION_THREAD_MESSAGES
				ByzanceLogger::debug("client: is disconnected\n");
				#endif

				_connected = false;
				_subscribed = false;

				// vyprázdní buffery, protože už jsou neplatné
				ByzanceClient::_buffer_yoda_outcomming->clear();
				ByzanceClient::_buffer_yoda_incomming->clear();

				ByzanceClient::_buffer_device_outcomming->clear();
				ByzanceClient::_buffer_device_incomming->clear();


				// pomale blikani ledkou == odpojeno
				//Byzance::_sysLedSpeed = 5;

				ByzanceLogger::info("client: ip address = %s\n", ByzanceClient::_eth->get_ip_address());
				ByzanceClient::_macAddress = (char*)ByzanceClient::_eth->get_mac_address();
				ByzanceLogger::info("client: mac address = %s\n", ByzanceClient::_macAddress);
				ByzanceLogger::info("client: id = %s\n", ByzanceClient::_client_id);
				//ByzanceLogger::info("BROKER IP:PORT\t= %s:%d\n", hostname, port);

				static char clientId[MQTT_MAX_TOPIC_SIZE];
				snprintf(clientId, sizeof(clientId), "yoda_%s", ByzanceClient::_client_id);

				// MQTT Connect
				MQTTPacket_connectData connect_data = MQTTPacket_connectData_initializer;
				connect_data.MQTTVersion = 3;
				connect_data.clientID.cstring = (char *)clientId;
				connect_data.username.cstring = ByzanceClient::_broker_username;
				connect_data.password.cstring = ByzanceClient::_broker_password;
				connect_data.keepAliveInterval = 15;

				#if ENABLE_COMMUNICATION_THREAD_MESSAGES
				ByzanceLogger::debug("client: connecting to broker\n");
				#endif

				rc = ByzanceClient::_client->connect(connect_data);
				if(rc){

					#if ENABLE_COMMUNICATION_THREAD_MESSAGES
					ByzanceLogger::debug("client: connect to broker failed (err=%d)\n", rc);
					#endif

					// disconnect nepomaha, protoze pokud spadne Homer,
					// tak disconnect MQTT zprava nikdy neprijde Homerovi a vyhazuje chybu

					// je treba znicit instanci clienta a pod nim i instanci socketu
					// vlakno se v dalsim kole pokusi samo znovu napojit
					delete(ByzanceClient::_client);
					ByzanceClient::_client = NULL;

					delete(ByzanceClient::_mqttsocket);
					ByzanceClient::_mqttsocket = NULL;

				} else {

					#if ENABLE_COMMUNICATION_THREAD_MESSAGES
					ByzanceLogger::info("client: connected to %s:%d\n", ByzanceClient::_broker_hostname, ByzanceClient::_broker_port);
					#endif

					_connected = true;

					/*
					 * MQTT SUBSCRIBE
					 */
					ByzanceClient::subscribe();

					#if ENABLE_COMMUNICATION_THREAD_MESSAGES
					ByzanceLogger::info("client: subscribed\n");
					#endif

					_subscribed = true;

					report_new_connection();

				}

			}

		// socket disconnected
    	} else {

			#if ENABLE_COMMUNICATION_THREAD_MESSAGES
    		ByzanceLogger::debug("client_socket: is disconnected\n");
			#endif

			/*
			 * CONNECT SOCKET
			 */

			#if ENABLE_COMMUNICATION_THREAD_MESSAGES
			ByzanceLogger::debug("client_socket: connecting to %s:%d\n", ByzanceClient::_broker_hostname, ByzanceClient::_broker_port);
			#endif

			rc = ByzanceClient::_mqttsocket->connect(const_cast<char*>(ByzanceClient::_broker_hostname), ByzanceClient::_broker_port);
			if(rc){

				#if ENABLE_COMMUNICATION_THREAD_MESSAGES
				ByzanceLogger::error("client_socket: connect failed (error=%d)\n", rc);
				#endif

				// pokud se nepodari pripojit socket, nepomuze disconnect a connect
				// musi se aktualni instance znicit
				// v dalsim kole vlakna se detekuje, ze instance neni vytvorena a vytvori se

				delete(ByzanceClient::_mqttsocket);
				ByzanceClient::_mqttsocket = NULL;

				Thread::wait(200);
			} else {
				#if ENABLE_COMMUNICATION_THREAD_MESSAGES
				ByzanceLogger::debug("client_socket: >>> CONNECTED TO %s:%d\n", ByzanceClient::_broker_hostname, ByzanceClient::_broker_port);
				#endif
			}

    	}

    }
}

void ByzanceClient::subscribe(){

	int rc = 0;
	int send_attempt = 0;

	 /*
	 * Subscribe to DIGITAL_IN subtopic
	 */
	static char *topic_digital;
	// TODO: dynamicka alokace, kontrolovat navratovou hodnotu
	// TODO: nebo jeste lepe - spocitat si, kolik znaku bude mit retezec po sprintf a vyrobit si pole presne o teto velikosti
	asprintf(&topic_digital, "yoda_%s/digital_in/+", ByzanceClient::_client_id);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_digital);
	do{
		rc = ByzanceClient::_client->subscribe(topic_digital, MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d), attempt #%d/%d\n", topic_digital, rc, send_attempt, CLIENT_NUMBER_OF_SEND_ATTEMPTS);

			send_attempt++;

			if(send_attempt>=CLIENT_NUMBER_OF_SEND_ATTEMPTS){
				// je treba znicit instanci clienta a pod nim i instanci socketu
				// vlakno se v dalsim kole pokusi samo znovu napojit
				delete(ByzanceClient::_client);
				ByzanceClient::_client = NULL;

				delete(ByzanceClient::_mqttsocket);
				ByzanceClient::_mqttsocket = NULL;

				return;
			}

			Thread::wait(500);

		} else {
			send_attempt = 0;
		}
	} while(rc);

	/*
	 * Subscribe to ANALOG_IN subtopic
	 */
	static char *topic_analog;
	// TODO: dynamicka alokace, kontrolovat navratovou hodnotu
	// TODO: nebo jeste lepe - spocitat si, kolik znaku bude mit retezec po sprintf a vyrobit si pole presne o teto velikosti
	asprintf(&topic_analog, "yoda_%s/analog_in/+", ByzanceClient::_client_id);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_analog);
	do{
		rc = ByzanceClient::_client->subscribe(topic_analog, MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d), attempt #%d/%d\n", topic_analog, rc, send_attempt, CLIENT_NUMBER_OF_SEND_ATTEMPTS);

			send_attempt++;

			if(send_attempt>=CLIENT_NUMBER_OF_SEND_ATTEMPTS){
				// je treba znicit instanci clienta a pod nim i instanci socketu
				// vlakno se v dalsim kole pokusi samo znovu napojit
				delete(ByzanceClient::_client);
				ByzanceClient::_client = NULL;

				delete(ByzanceClient::_mqttsocket);
				ByzanceClient::_mqttsocket = NULL;

				return;
			}

			Thread::wait(500);

		} else {
			send_attempt = 0;
		}
	} while(rc);

	/*
	 * Subscribe to MESSAGE_IN subtopic
	 */
	static char* topic_message;
	// TODO: dynamicka alokace, kontrolovat navratovou hodnotu
	// TODO: nebo jeste lepe - spocitat si, kolik znaku bude mit retezec po sprintf a vyrobit si pole presne o teto velikosti
	asprintf(&topic_message, "yoda_%s/message_in/+", ByzanceClient::_client_id);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_message);
	do{
		rc = ByzanceClient::_client->subscribe(topic_message, MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d), attempt #%d/%d\n", topic_message, rc, send_attempt, CLIENT_NUMBER_OF_SEND_ATTEMPTS);

			send_attempt++;

			if(send_attempt>=CLIENT_NUMBER_OF_SEND_ATTEMPTS){
				// je treba znicit instanci clienta a pod nim i instanci socketu
				// vlakno se v dalsim kole pokusi samo znovu napojit
				delete(ByzanceClient::_client);
				ByzanceClient::_client = NULL;

				delete(ByzanceClient::_mqttsocket);
				ByzanceClient::_mqttsocket = NULL;

				return;
			}

			Thread::wait(500);

		} else {
			send_attempt = 0;
		}
	} while(rc);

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
	asprintf(&topic_command, "yoda_%s/command_in/#", ByzanceClient::_client_id);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_command);
	do{
		rc = ByzanceClient::_client->subscribe(topic_command, MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d), attempt #%d/%d\n", topic_command, rc, send_attempt, CLIENT_NUMBER_OF_SEND_ATTEMPTS);

			send_attempt++;

			if(send_attempt>=CLIENT_NUMBER_OF_SEND_ATTEMPTS){
				// je treba znicit instanci clienta a pod nim i instanci socketu
				// vlakno se v dalsim kole pokusi samo znovu napojit
				delete(ByzanceClient::_client);
				ByzanceClient::_client = NULL;

				delete(ByzanceClient::_mqttsocket);
				ByzanceClient::_mqttsocket = NULL;

				return;
			}

			Thread::wait(500);

		} else {
			send_attempt = 0;
		}
	} while(rc);

	/*
	 * Subscribe to SETTINGS_IN subtopic
	 */
	static char* topic_settings;
	// TODO: dynamicka alokace, kontrolovat navratovou hodnotu
		// TODO: nebo jeste lepe - spocitat si, kolik znaku bude mit retezec po sprintf a vyrobit si pole presne o teto velikosti
	asprintf(&topic_settings, "yoda_%s/settings_in/+", ByzanceClient::_client_id);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_settings);
	do{
		rc = ByzanceClient::_client->subscribe(topic_settings, MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d), attempt #%d/%d\n", topic_settings, rc, send_attempt, CLIENT_NUMBER_OF_SEND_ATTEMPTS);

			send_attempt++;

			if(send_attempt>=CLIENT_NUMBER_OF_SEND_ATTEMPTS){
				// je treba znicit instanci clienta a pod nim i instanci socketu
				// vlakno se v dalsim kole pokusi samo znovu napojit
				delete(ByzanceClient::_client);
				ByzanceClient::_client = NULL;

				delete(ByzanceClient::_mqttsocket);
				ByzanceClient::_mqttsocket = NULL;

				return;
			}

			Thread::wait(500);

		} else {
			send_attempt = 0;
		}
	} while(rc);

	/*
	 * Subscribe to INFO_IN subtopic
	 */
	static char* topic_info;
	// TODO: dynamicka alokace, kontrolovat navratovou hodnotu
		// TODO: nebo jeste lepe - spocitat si, kolik znaku bude mit retezec po sprintf a vyrobit si pole presne o teto velikosti
	asprintf(&topic_info, "yoda_%s/info_in/+", ByzanceClient::_client_id);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_info);
	do{
		rc = ByzanceClient::_client->subscribe(topic_info, MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d), attempt #%d/%d\n", topic_info, rc, send_attempt, CLIENT_NUMBER_OF_SEND_ATTEMPTS);

			send_attempt++;

			if(send_attempt>=CLIENT_NUMBER_OF_SEND_ATTEMPTS){
				// je treba znicit instanci clienta a pod nim i instanci socketu
				// vlakno se v dalsim kole pokusi samo znovu napojit
				delete(ByzanceClient::_client);
				ByzanceClient::_client = NULL;

				delete(ByzanceClient::_mqttsocket);
				ByzanceClient::_mqttsocket = NULL;

				return;
			}

			Thread::wait(500);

		} else {
			send_attempt = 0;
		}
	} while(rc);

	/*
	 * Subscribe to DEBUG_IN subtopic
	 */
	static char* topic_debug;
	// TODO: dynamicka alokace, kontrolovat navratovou hodnotu
		// TODO: nebo jeste lepe - spocitat si, kolik znaku bude mit retezec po sprintf a vyrobit si pole presne o teto velikosti
	asprintf(&topic_debug, "yoda_%s/debug_in/#", ByzanceClient::_client_id);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_debug);
	do{
		rc = ByzanceClient::_client->subscribe(topic_debug, MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d), attempt #%d/%d\n", topic_debug, rc, send_attempt, CLIENT_NUMBER_OF_SEND_ATTEMPTS);

			send_attempt++;

			if(send_attempt>=CLIENT_NUMBER_OF_SEND_ATTEMPTS){
				// je treba znicit instanci clienta a pod nim i instanci socketu
				// vlakno se v dalsim kole pokusi samo znovu napojit
				delete(ByzanceClient::_client);
				ByzanceClient::_client = NULL;

				delete(ByzanceClient::_mqttsocket);
				ByzanceClient::_mqttsocket = NULL;

				return;
			}

			Thread::wait(500);

		} else {
			send_attempt = 0;
		}
	} while(rc);

	/*
	 * Subscribe to DEVICE_IN subtopic
	 */
	static char* topic_device;
	// TODO: dynamicka alokace, kontrolovat navratovou hodnotu
	// TODO: nebo jeste lepe - spocitat si, kolik znaku bude mit retezec po sprintf a vyrobit si pole presne o teto velikosti
	asprintf(&topic_device, "yoda_%s/device_in/#", ByzanceClient::_client_id);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_device);
	do{
		rc = ByzanceClient::_client->subscribe(topic_device, MQTT::QOS1, &ByzanceClient::mqtt_packet_device);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d), attempt #%d/%d\n", topic_device, rc, send_attempt, CLIENT_NUMBER_OF_SEND_ATTEMPTS);

			send_attempt++;

			if(send_attempt>=CLIENT_NUMBER_OF_SEND_ATTEMPTS){
				// je treba znicit instanci clienta a pod nim i instanci socketu
				// vlakno se v dalsim kole pokusi samo znovu napojit
				delete(ByzanceClient::_client);
				ByzanceClient::_client = NULL;

				delete(ByzanceClient::_mqttsocket);
				ByzanceClient::_mqttsocket = NULL;

				return;
			}

			Thread::wait(500);

		} else {
			send_attempt = 0;
		}
	} while(rc);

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

	// potom co se yoda připojí, tak se ještě subscribuje
	// dokud neproběhnou obě části, tak zahazuje všechny zprávy
	if(_subscribed && _connected){

		ByzanceLogger::info("client: yoda message arrived\n");

		std::size_t pos;
		string topic_pomocny;

		topic_pomocny.assign((char*)md.topicName.lenstring.data, md.topicName.lenstring.len);

		// topic vypadá jako yoda_XXXXX/command_in/blablabla

		// najde první lomítko
		pos=topic_pomocny.find("/");
		if (pos!=std::string::npos){
			message_struct msg;

			// usekne všechno před prvním lomítkem (včetně)
			msg.topic = topic_pomocny.substr(pos+1);
			msg.payload.assign((char*)md.message.payload, md.message.payloadlen);

			ByzanceLogger::info("client: yoda message topic=%s\n", msg.topic.c_str());

			uint32_t rc;
			rc = ByzanceClient::_buffer_yoda_incomming->add_message(&msg);
			if(rc){
				_buffer_overflow_function_pointer.call(rc);
			} else {
				ByzanceLogger::info("client: device message added successfully\n");
			}
		}

	} else {

		_buffer_overflow_function_pointer.call(4321);

		// ještě nejsem připojený nebo subscribnutý -> ignoruju příchozí zprávy
		ByzanceLogger::info("client: yoda message ignoring\n");
	}
}

/*
 * Do tohoto callbacku budou chodit vsechny zpravy z topicu
 * yoda_xxxx/device_in/device_address, které pošle HOMER
 */
void ByzanceClient::mqtt_packet_device(MQTT::MessageData& md) {

	// potom co se yoda připojí, tak se ještě subscribuje
	// dokud neproběhnou obě části, tak zahazuje všechny zprávy
	if(_subscribed && _connected){

		ByzanceLogger::info("client: device message arrived\n");

		std::size_t pos;
		string topic_pomocny;

		topic_pomocny.assign((char*)md.topicName.lenstring.data, md.topicName.lenstring.len);

		// topic vypadá jako yoda_XXXXX/device_in/XXXXXXX/command_in/blablabla

		// najde první lomítko
		pos=topic_pomocny.find("/");
		// najde druhé lomítko
		pos=topic_pomocny.find("/", pos+1);
		if (pos!=std::string::npos){
			message_struct msg;

			// usekne všechno před druhým lomítkem (včetně)
			msg.topic = topic_pomocny.substr(pos+1);
			msg.payload.assign((char*)md.message.payload, md.message.payloadlen);

			ByzanceLogger::debug("client: device message topic=%s\n", msg.topic.c_str());

			uint32_t rc;
			rc = ByzanceClient::_buffer_device_incomming->add_message(&msg);
			if(rc){
				_buffer_overflow_function_pointer.call(rc);
			} else {
				ByzanceLogger::debug("client: device message added successfully\n");
			}
		}

	} else {

		_buffer_overflow_function_pointer.call(1234);

		// ještě nejsem připojený nebo subscribnutý -> ignoruju příchozí zprávy
		ByzanceLogger::info("client: device message ignoring\n");
	}
}

/*
 * Vrací 0, pokud se podařilo přidat zprávu k odeslání
 * jinak vrací nějaké číslo chyby
 */
char ByzanceClient::send_yoda_message(message_struct* ms){
	char rc;
	rc = ByzanceClient::_buffer_yoda_outcomming->add_message(ms);
	return rc;
}

/*
 * Vrací 0, pokud se podařilo přidat zprávu k odeslání
 * jinak vrací nějaké číslo chyby
 *
 * prefix yoda_XXXX/device_out/ se přidá automaticky
 */
char ByzanceClient::send_device_message(message_struct* ms){
	char rc;
	rc = ByzanceClient::_buffer_device_outcomming->add_message(ms);
	return rc;
}

/*
 * Vrací 0, pokud je nějaká zpráva k přečtení
 * jinak vrací nějaké číslo chyby
 */
char ByzanceClient::get_yoda_message(message_struct* ms) {

	// potom co se yoda připojí, tak se ještě subscribuje
	// dokud neproběhnou obě části, tak z něho nepůjdou vyndávat zprávy
	if(_subscribed && _connected){
		char rc;
		uint32_t buffer_size;

		rc = ByzanceClient::_buffer_yoda_incomming->size(&buffer_size);

		if((rc==MQTT_BUFFER_OK)&&(buffer_size>0)){
			ByzanceLogger::info("client: available YODA message\n");

			ByzanceClient::_buffer_yoda_incomming->pick_up_message(ms);
			return MQTT_BUFFER_OK;
		}

		return MQTT_BUFFER_EMPTY;

	} else {

		// nejsem připojený, nebo subscribnutý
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

	// potom co se yoda připojí, tak se ještě subscribuje
	// dokud neproběhnou obě části, tak z něho nepůjdou vyndávat zprávy
	if(_subscribed && _connected){
		char rc;
		uint32_t buffer_size;

		rc = ByzanceClient::_buffer_device_incomming->size(&buffer_size);

		if((rc==MQTT_BUFFER_OK)&&(buffer_size>0)){
			ByzanceLogger::info("client: available DEVICE message\n");

			ByzanceClient::_buffer_device_incomming->pick_up_message(ms);
			return MQTT_BUFFER_OK;
		}

		return MQTT_BUFFER_EMPTY;

	} else {

		// nejsem připojený, nebo subscribnutý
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
	return _connected;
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







