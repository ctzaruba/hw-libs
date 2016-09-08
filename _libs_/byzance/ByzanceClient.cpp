#if defined(TARGET_BYZANCE_YODAG2)

#include "mbed.h"
#include "ByzanceClient.h"
#include "extmem_config.h"

#include "ByzanceLogger.h"

#include "support_functions.h"
#include "MqttBuffer.h"

char	*ByzanceClient::_normal_broker_hostname;
int		ByzanceClient::_normal_broker_port;
char	*ByzanceClient::_normal_broker_username;
char	*ByzanceClient::_normal_broker_password;

ExtMem	*ByzanceClient::_extmem;

bool ByzanceClient::_connected;

EthernetInterface                                                                           *ByzanceClient::_eth;
MQTTSocket                                                                                  *ByzanceClient::_socket;
MQTT::Client<MQTTSocket, Countdown, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>        *ByzanceClient::_client;

/*
 * Threads
 */
Thread *ByzanceClient::_thread_connection;
//Thread *ByzanceClient::_thread_sending;

char *ByzanceClient::_macAddress;
char *ByzanceClient::_client_id;

MqttBuffer *ByzanceClient::_buffer_yoda_incomming;
MqttBuffer *ByzanceClient::_buffer_yoda_outcomming;
MqttBuffer *ByzanceClient::_buffer_device_incomming;
MqttBuffer *ByzanceClient::_buffer_device_outcomming;

void ByzanceClient::init(ExtMem* extmem, char* full_id) {

	_extmem = extmem;
	_client_id = full_id;

	_connected = false;

	/*
	 * MQTT HOSTNAME + PORT READ
	 */
	static char	tmp_ip[4];
	static char	mqtt_hostname[32];
	static int		mqtt_port;

	_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_IP, tmp_ip, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_IP);
	_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PORT, &mqtt_port, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PORT);

	/*
	 * TODO: odkomentovat validaci IP adresy
	 */
	//if((mqttIP[0]=0x00) && (mqttIP[1]=0x00) && (mqttIP[2]=0x00) && (mqttIP[3]=0x00)) return BYZANCE_IP_ERROR;
	//if((mqttIP[0]=0xFF) && (mqttIP[1]=0xFF) && (mqttIP[2]=0xFF) && (mqttIP[3]=0xFF)) return BYZANCE_IP_ERROR;

	//if((mqttPort == 0x00000000) || (mqttPort == 0xFFFFFFFF)) return BYZANCE_IP_ERROR;

	sprintf(mqtt_hostname, "%d.%d.%d.%d", tmp_ip[0], tmp_ip[1], tmp_ip[2], tmp_ip[3]);

	ByzanceClient::_normal_broker_hostname = mqtt_hostname;
	ByzanceClient::_normal_broker_port = mqtt_port;

	ByzanceLogger::debug("Broker IP   = %s\n", ByzanceClient::_normal_broker_hostname);
	ByzanceLogger::debug("Broker PORT = %d\n", ByzanceClient::_normal_broker_port);

	/*
	 * MQTT USERNAME + PASSWORD READ
	 */

	static char mqtt_username[64];
	static char mqtt_password[64];

	_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_USERNAME, mqtt_username, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_USERNAME);
	_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PASSWORD, mqtt_password, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PASSWORD);

	//if((mqtt_username[0] == 0x00)||(mqtt_username[0] == 0xFF)) return BYZANCE_MQTT_CREDENTIAL_ERROR;
	//if((mqtt_password[0] == 0x00)||(mqtt_password[0] == 0xFF)) return BYZANCE_MQTT_CREDENTIAL_ERROR;

	ByzanceClient::_normal_broker_username = mqtt_username;
	ByzanceClient::_normal_broker_password = mqtt_password;

	ByzanceLogger::debug("Broker username = %s\n", ByzanceClient::_normal_broker_username);
	ByzanceLogger::debug("broker password = %s\n", ByzanceClient::_normal_broker_password);
  
	ByzanceClient::_thread_connection	= new Thread(osPriorityLow, 12000);
	//ByzanceClient::_thread_sending		= new Thread(osPriorityLow, 8000);

	ByzanceClient::_buffer_yoda_incomming = new MqttBuffer;
	ByzanceClient::_buffer_yoda_outcomming = new MqttBuffer;
	ByzanceClient::_buffer_device_incomming = new MqttBuffer;
	ByzanceClient::_buffer_device_outcomming = new MqttBuffer;
}

void ByzanceClient::run() {
	ByzanceClient::_thread_connection	->start(&ByzanceClient::thread_connection);
	//ByzanceClient::_thread_sending		->start(&ByzanceClient::thread_sending);
}

void ByzanceClient::stop() {
	ByzanceClient::_thread_connection	->terminate();
	//ByzanceClient::_thread_sending		->terminate();
}

void ByzanceClient::send() {

	uint32_t buffer_size;
	char rc;


		/*
		 * NEODESLANÁ YODA ZPRÁVA
		 */
		rc = ByzanceClient::_buffer_yoda_outcomming->size(&buffer_size);

		while((rc==MQTT_BUFFER_OK)&&(buffer_size>0)){
			ByzanceLogger::info("sender: rc=%d, size=%d\n", rc, buffer_size);

			ByzanceLogger::info("sender: yoda outcomming message sending\n");

			message_struct msg;
			ByzanceClient::_buffer_yoda_outcomming->pick_up_message(&msg);

			// přidá se prefix "yoda_XXXX/"
			msg.topic="/" + msg.topic;
			msg.topic=ByzanceClient::_client_id + msg.topic;
			msg.topic="yoda_" + msg.topic;

			ByzanceClient::_client->publish(msg.topic.c_str(), (char*)msg.payload.c_str(), msg.payload.length(), MQTT::QOS1);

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

			ByzanceClient::_client->publish(msg.topic.c_str(), (char*)msg.payload.c_str(), msg.payload.length(), MQTT::QOS1);

			rc = ByzanceClient::_buffer_device_outcomming->size(&buffer_size);
		}

		#ifdef ZATIM_SE_NEPOUZIJE
		/*
		 * VYŘIZOVÁNÍ PŘIJATÝCH ZPRÁV
		 */
		rc = ByzanceCore::_incomming_mqtt_buffer->size(&buffer_size);
		ByzanceLogger::info("... incomming rc=%d, size=%d\n", rc, buffer_size);

		while((rc==MQTT_BUFFER_OK)&&(buffer_size>0)){
			ByzanceLogger::info(">>> Vyrizuju prichozi MQTT zpravu\n");

			message_struct msg;
			ByzanceCore::_incomming_mqtt_buffer->get_message(&msg);

			// zjistí se, do jakého topicu zpráva patří a pošle se tam
			std::size_t pos;

			// command_in
			pos=msg.topic.find("command_in/");
			if (pos!=std::string::npos){
				mqtt_process_incomming_json(&msg);
			}

			// settings_in
			pos=msg.topic.find("settings_in/");
			if (pos!=std::string::npos){
				mqtt_process_incomming_json(&msg);
			}

			// info_in
			pos=msg.topic.find("info_in/");
			if (pos!=std::string::npos){
				mqtt_process_incomming_json(&msg);
			}

			// analog_in
			pos=msg.topic.find("analog_in/");
			if (pos!=std::string::npos){
				mqtt_process_incomming_data(&msg);
			}

			// digital_in
			pos=msg.topic.find("digital_in/");
			if (pos!=std::string::npos){
				mqtt_process_incomming_data(&msg);
			}

			// message_in
			pos=msg.topic.find("message_in/");
			if (pos!=std::string::npos){
				mqtt_process_incomming_data(&msg);
			}

			rc = ByzanceCore::_incomming_mqtt_buffer->size(&buffer_size);
		}
		#endif


}

// protected:
void ByzanceClient::thread_connection() {

	int rc;
	int rc2;

	/*
	 * ETHERNET - CREATE
	 * tohle by se mělo vytvořit jenom jednou
	 */
	if(ByzanceClient::_eth == NULL){
		ByzanceClient::_eth = new EthernetInterface();
		#if ENABLE_COMMUNICATION_THREAD_MESSAGES
		ByzanceLogger::debug("ethernet: created\n");
		#endif
	} else {
		#if ENABLE_COMMUNICATION_THREAD_MESSAGES
		ByzanceLogger::debug("ethernet: already existing\n");
		#endif
	}

	/*
	 * ETHERNET - CONNECT
	 */
	do{
		#if ENABLE_COMMUNICATION_THREAD_MESSAGES
		ByzanceLogger::debug("ethernet: connecting\n");
		#endif
		rc = ByzanceClient::_eth->connect();
		if(rc){
			#if ENABLE_COMMUNICATION_THREAD_MESSAGES
			ByzanceLogger::debug("ethernet: connect failed (err=%d)\n", rc);
			#endif
			do{
				#if ENABLE_COMMUNICATION_THREAD_MESSAGES
				ByzanceLogger::debug("ethernet: disconnecting\n");
				#endif
				rc2 = ByzanceClient::_eth->disconnect();
				if(rc2){
					#if ENABLE_COMMUNICATION_THREAD_MESSAGES
					ByzanceLogger::debug("ethernet: disconnect failed (err=%d)\n", rc2);
					#endif
					wait_ms(100);
    		   }
    	   } while (rc2);
       }
	} while(rc);

	#if ENABLE_COMMUNICATION_THREAD_MESSAGES
    ByzanceLogger::debug("ethernet: >>> FUNGUJE\n");
	#endif

    /*
     * MQTT THREAD WHILE
     */
    while(true) {

    	/*
    	 * CREATE SOCKET
    	 */
    	if(ByzanceClient::_socket==NULL){
			ByzanceClient::_socket = new MQTTSocket(ByzanceClient::_eth);
			#if ENABLE_COMMUNICATION_THREAD_MESSAGES
			ByzanceLogger::debug("socket: >>> created\n");
			#endif
    	}

    	if((ByzanceClient::_socket->isConnected())){

			#if ENABLE_COMMUNICATION_THREAD_MESSAGES
			ByzanceLogger::debug("socket: is connected\n");
			#endif

	    	/*
	    	 * CREATE CLIENT
	    	 */
			if(ByzanceClient::_client==NULL){
				ByzanceClient::_client = new MQTT::Client<MQTTSocket, Countdown, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>(*ByzanceClient::_socket, 15000);
				#if ENABLE_COMMUNICATION_THREAD_MESSAGES
				ByzanceLogger::debug("client: created\n");
				#endif
			}

			if (ByzanceClient::_client->isConnected()) {

				#if ENABLE_COMMUNICATION_THREAD_MESSAGES
				ByzanceLogger::debug("client: is connected\n");
				#endif

				/*
				 * klient je připojený, pustí se odesílací vlákno
				 */
				_connected = true;

				/*
				 * CLIENT YIELD, kde si MQTT klient přijme a vyblije svoje věci
				 */
				rc = ByzanceClient::_client->yield(100);
				ByzanceClient::send();

				// docasne, aby to nespadlo po shozeni klienta
				//Thread::wait(100);

			} else {

				#if ENABLE_COMMUNICATION_THREAD_MESSAGES
				ByzanceLogger::debug("client: is disconnected\n");
				#endif

				_connected = false;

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
				connect_data.username.cstring = ByzanceClient::_normal_broker_username;
				connect_data.password.cstring = ByzanceClient::_normal_broker_password;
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
					delete(ByzanceClient::_client);
					ByzanceClient::_client = NULL;

					delete(ByzanceClient::_socket);
					ByzanceClient::_socket = NULL;

				} else {

					#if ENABLE_COMMUNICATION_THREAD_MESSAGES
					ByzanceLogger::info("client: >>> connected\n");
					#endif

					/*
					 * MQTT SUBSCRIBE
					 */
					ByzanceClient::subscribe();

					#if ENABLE_COMMUNICATION_THREAD_MESSAGES
					ByzanceLogger::info("client: >>> subscribed\n");
					#endif

					//Byzance::mqtt_send_init_state();

				}

			}

		// socket disconnected
    	} else {

			#if ENABLE_COMMUNICATION_THREAD_MESSAGES
    		ByzanceLogger::debug("socket: is disconnected\n");
			#endif

			/*
			 * CONNECT SOCKET
			 */

			#if ENABLE_COMMUNICATION_THREAD_MESSAGES
			ByzanceLogger::debug("socket: connecting to %s:%d\n", ByzanceClient::_normal_broker_hostname, ByzanceClient::_normal_broker_port);
			#endif

			rc = ByzanceClient::_socket->connect(const_cast<char*>(ByzanceClient::_normal_broker_hostname), ByzanceClient::_normal_broker_port);
			if(rc){

				// pokud se nepodari pripojit socket, nepomuze disconnect a connect
				// musi se aktualni instance znicit
				// v dalsim kole vlakna se detekuje, ze instance neni vytvorena a vytvori se

				delete(ByzanceClient::_socket);
				ByzanceClient::_socket = NULL;

				Thread::wait(200);
			} else {
				#if ENABLE_COMMUNICATION_THREAD_MESSAGES
				ByzanceLogger::debug("socket: >>> CONNECTED TO %s:%d\n", ByzanceClient::_normal_broker_hostname, ByzanceClient::_normal_broker_port);
				#endif
			}

    	}

    }
}

void ByzanceClient::subscribe(){

	int rc;

	 /*
	 * Subscribe to DIGITAL_IN subtopic
	 */
	static char topic_digital[MQTT_MAX_TOPIC_SIZE];
	snprintf(topic_digital, sizeof(topic_digital), "yoda_%s/digital_in/+", ByzanceClient::_client_id);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_digital);
	do{
		rc = ByzanceClient::_client->subscribe(topic_digital, MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d)\n", topic_digital, rc);
			wait_ms(100);
		}
	} while(rc);

	/*
	 * Subscribe to ANALOG_IN subtopic
	 */
	static char topic_analog[MQTT_MAX_TOPIC_SIZE];
	snprintf(topic_analog, sizeof(topic_analog), "yoda_%s/analog_in/+", ByzanceClient::_client_id);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_analog);
	do{
		rc = ByzanceClient::_client->subscribe(topic_analog, MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d)\n", topic_analog, rc);
			wait_ms(100);
		}
	} while(rc);

	/*
	 * Subscribe to MESSAGE_IN subtopic
	 */
	static char topic_message[MQTT_MAX_TOPIC_SIZE];
	snprintf(topic_message, sizeof(topic_message), "yoda_%s/message_in/+", ByzanceClient::_client_id);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_message);
	do{
		rc = ByzanceClient::_client->subscribe(topic_message, MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d)\n", topic_message, rc);
			wait_ms(100);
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
	static char topic_command[MQTT_MAX_TOPIC_SIZE];
	sprintf(topic_command, "yoda_%s/command_in/#", ByzanceClient::_client_id);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_command);
	do{
		rc = ByzanceClient::_client->subscribe(topic_command, MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d)\n", topic_command, rc);
			wait_ms(100);
		}
	} while(rc);

	/*
	 * Subscribe to SETTINGS_IN subtopic
	 */
	static char topic_settings[MQTT_MAX_TOPIC_SIZE];
	snprintf(topic_settings, sizeof(topic_settings), "yoda_%s/settings_in/+", ByzanceClient::_client_id);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_settings);
	do{
		rc = ByzanceClient::_client->subscribe(topic_settings, MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d)\n", topic_settings, rc);
			wait_ms(100);
		}
	} while(rc);


	/*
	 * Subscribe to INFO_IN subtopic
	 */
	static char topic_info[MQTT_MAX_TOPIC_SIZE];
	snprintf(topic_info, sizeof(topic_info), "yoda_%s/info_in/+", ByzanceClient::_client_id);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_info);
	do{
		rc = ByzanceClient::_client->subscribe(topic_info, MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d)\n", topic_info, rc);
			wait_ms(100);
		}
	} while(rc);

	/*
	 * Subscribe to DEBUG_IN subtopic
	 */
	static char topic_debug[MQTT_MAX_TOPIC_SIZE];
	snprintf(topic_debug, sizeof(topic_debug), "yoda_%s/debug_in/#", ByzanceClient::_client_id);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_debug);
	do{
		rc = ByzanceClient::_client->subscribe(topic_debug, MQTT::QOS1, &ByzanceClient::mqtt_packet_yoda);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d)n", topic_debug, rc);
			wait_ms(100);
		}
	} while(rc);

	/*
	 * Subscribe to DEVICE_IN subtopic
	 */
	static char topic_device[MQTT_MAX_TOPIC_SIZE];
	snprintf(topic_device, sizeof(topic_device), "yoda_%s/device_in/#", ByzanceClient::_client_id);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_device);
	do{
		rc = ByzanceClient::_client->subscribe(topic_device, MQTT::QOS1, &ByzanceClient::mqtt_packet_device);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d)\n", topic_device, rc);
			wait_ms(100);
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

	ByzanceLogger::info("yoda message: arrived\n");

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

		ByzanceLogger::debug("yoda message: topic=%s\n", msg.topic.c_str());

		int rc;
		rc = ByzanceClient::_buffer_yoda_incomming->add_message(msg);
		if(rc){
			ByzanceLogger::debug("yoda message: error while saving (code=%d)\n", rc);
		} else {
			ByzanceLogger::debug("device message: added successfully\n", rc);
		}
	}
}

/*
 * Do tohoto callbacku budou chodit vsechny zpravy z topicu
 * yoda_xxxx/device_in/device_address, které pošle HOMER
 */
void ByzanceClient::mqtt_packet_device(MQTT::MessageData& md) {

	ByzanceLogger::info("device message: arrived\n");

	std::size_t pos;
	string topic_pomocny;

	topic_pomocny.assign((char*)md.topicName.lenstring.data, md.topicName.lenstring.len);

	// topic vypadá jako yoda_XXXXX/device_in/command_in/blablabla

	// najde první lomítko
	pos=topic_pomocny.find("/");
	// najde druhé lomítko
	pos=topic_pomocny.find("/", pos+1);
	if (pos!=std::string::npos){
		message_struct msg;

		// usekne všechno před druhým lomítkem (včetně)
		msg.topic = topic_pomocny.substr(pos+1);
		msg.payload.assign((char*)md.message.payload, md.message.payloadlen);

		ByzanceLogger::debug("device message: topic=%s\n", msg.topic.c_str());

		int rc;
		rc = ByzanceClient::_buffer_device_incomming->add_message(msg);
		if(rc){
			ByzanceLogger::debug("device message: error while saving (code=%d)\n", rc);
		} else {
			ByzanceLogger::debug("device message: added successfully\n", rc);
		}
	}
}

/*
 * Vrací 0, pokud se podařilo přidat zprávu k odeslání
 * jinak vrací nějaké číslo chyby
 */
char ByzanceClient::send_yoda_message(message_struct ms){
	char rc;
	rc = ByzanceClient::_buffer_yoda_outcomming->add_message(ms);;
	return rc;
}

/*
 * Vrací 0, pokud se podařilo přidat zprávu k odeslání
 * jinak vrací nějaké číslo chyby
 *
 * prefix yoda_XXXX/device_out/ se přidá automaticky
 */
char ByzanceClient::send_device_message(message_struct ms){
	char rc;
	rc = ByzanceClient::_buffer_device_outcomming->add_message(ms);;
	return rc;
}

/*
 * Vrací 0, pokud je nějaká zpráva k přečtení
 * jinak vrací nějaké číslo chyby
 */
char ByzanceClient::get_yoda_message(message_struct* ms) {

	char rc;
	uint32_t buffer_size;

	rc = ByzanceClient::_buffer_yoda_incomming->size(&buffer_size);

	if((rc==MQTT_BUFFER_OK)&&(buffer_size>0)){
		ByzanceLogger::info("client: available YODA message\n");

		ByzanceClient::_buffer_yoda_incomming->pick_up_message(ms);
		return MQTT_BUFFER_OK;
	}

	return MQTT_BUFFER_EMPTY;
}

/*
 * Vrací 0, pokud je nějaká zpráva k přečtení
 * jinak vrací nějaké číslo chyby
 *
 * prefix yoda_XXXX/device_out/ je už odstraněný
 */
char ByzanceClient::get_device_message(message_struct* ms) {

	char rc;
	uint32_t buffer_size;

	rc = ByzanceClient::_buffer_device_incomming->size(&buffer_size);

	if((rc==MQTT_BUFFER_OK)&&(buffer_size>0)){
		ByzanceLogger::info("client: available DEVICE message\n");

		ByzanceClient::_buffer_device_incomming->pick_up_message(ms);
		return MQTT_BUFFER_OK;
	}

	return MQTT_BUFFER_EMPTY;

}

/*
void Byzance::mqtt_send_init_state() {
    char 				buffer[MQTT_MAX_SINGLE_BUFF];
    message_struct 		msg;

    snprintf(buffer, MQTT_MAX_TOPIC_SIZE, "command_out/init_state");
	msg.topic = buffer;
	snprintf(buffer, MQTT_MAX_PAYLOAD_SIZE, "BUILD_ID=%s\n", TOSTRING(__BUILD_ID__));
	msg.payload = buffer;
	ByzanceCore::_outcomming_mqtt_buffer->add_message(msg);
}
*/


bool ByzanceClient::is_connected(){
	return _connected;
}

#endif







