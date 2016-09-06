#if defined(TARGET_BYZANCE_YODAG2)

#include "ByzanceLogger.h"
#include "ByzanceCore.h"
#include "Byzance_YODAG2.h"
#include "ByzanceMacros.h"

#include "extmem_config.h"
#include "intmem_config.h"

#include "ProtocolDefinitions.h"

/*
 * MQTT callback functions
 */
#include "YodaG2Commands.h"
#include "YodaG2Settings.h"
#include "YodaG2Info.h"
#include "YodaG2Device.h"

#include "YodaG2HttpServer.h"
#include "YodaG2SubscribeMQTT.h"

#include "MqttBuffer.h"

//#define ENABLE_ETH_CONNECTION

EthernetInterface                                                                           *Byzance::_eth;
MQTTSocket                                                                                  *Byzance::_socket;
MQTT::Client<MQTTSocket, Countdown, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>        *Byzance::_client;
Thread                                                                                      *Byzance::_mqttThread;
Thread                                                                                      *Byzance::_httpThread;
Thread                                                                                      *Byzance::_ledSysThread;
Thread                                                                                      *Byzance::_communicationThread;
char                                                                                        *Byzance::_macAddress;
char                                                                                        *Byzance::_fullID;

ExtMem	                                                        							*Byzance::_extmem;
PwmOut 																						*Byzance::_ledSys;
uint8_t 																					Byzance::_sysLedSpeed = 5;

ProtocolBus																					*Byzance::_pBus;

char	*Byzance::_normal_broker_ip;
int		Byzance::_normal_broker_port;
char	*Byzance::_normal_broker_username;
char	*Byzance::_normal_broker_password;

MqttBuffer *Byzance::_incomming_mqtt_buffer;
MqttBuffer *Byzance::_outcomming_mqtt_buffer;

/*
 * TODO: tyhle externy jsou prasečina
 * počítá se totiž s tím, že je má uživatel automaticky inicializované
 * což vůbec nemusí mít...
 */

extern DigitalOut		ledRed;
extern DigitalOut		ledGreen;

#if ENABLE_LED_SYS
extern DigitalOut		ledSys;
#endif

void Byzance::init(){
	// TODO potom vyhodit,
	// slouzi k vyrobe frekvence pro ethernetovy budic
	HAL_RCC_MCOConfig(RCC_MCO1, RCC_MCO1SOURCE_HSE, RCC_MCODIV_1);

	/*
 	 * INPUTS REGISTRATION
 	 */
	if (ByzanceCore::_analogInputs == NULL) {
		ByzanceCore::_analogInputs = new vector<ByzanceAnalogInputRegistration>;
	}
	if (ByzanceCore::_digitalInputs == NULL) {
		ByzanceCore::_digitalInputs = new vector<ByzanceDigitalInputRegistration>;
	}
	if (ByzanceCore::_messageInputs == NULL) {
		ByzanceCore::_messageInputs = new vector<ByzanceMessageInputRegistration>;
	}

	/*
	 * SYS LED
	 */
	Byzance::_ledSys = new PwmOut(LED_SYS);
	Byzance::_sysLedSpeed = 5;
	Byzance::_ledSysThread = new Thread(osPriorityLow, 1024);
	Byzance::_ledSysThread->start(&Byzance::led_sys_thread);


	/*
	 * EXTMEM INIT
	 */
	external_spiflash spi_settings;
	spi_settings.speed	 		= 21000000;
	spi_settings.manID	 		= 0x20;
	spi_settings.memType		= 0xBA;
	spi_settings.memCap 		= 0x17;
	spi_settings.size 			= SPIFLASH_SIZE;
	spi_settings.sectors 		= SPIFLASH_SECTORS;
	spi_settings.sector_size 	= SPIFLASH_SECTOR_SIZE;
	spi_settings.subsectors 	= SPIFLASH_SUBSECTORS;
	spi_settings.subsector_size = SPIFLASH_SUBSECTOR_SIZE;
	spi_settings.pages 			= SPIFLASH_PAGES;
	spi_settings.page_size 		= SPIFLASH_PAGE_SIZE;
	spi_settings.otp_bytes 		= SPIFLASH_OTP_BYTES;
	spi_settings.spi_mosi		= PC_3;
	spi_settings.spi_miso		= PC_2;
	spi_settings.spi_sck		= PB_10;
	spi_settings.spi_csn		= PD_7;
	Byzance::_extmem->init(&spi_settings);

	/*
	 * GET FULL ID
	 */
	static char full_id[32];
	get_full_id(full_id);
	Byzance::_fullID = full_id;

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

	Byzance::_normal_broker_ip = mqtt_hostname;
	Byzance::_normal_broker_port = mqtt_port;

	ByzanceLogger::debug("Broker IP   = %s\n", Byzance::_normal_broker_ip);
	ByzanceLogger::debug("Broker PORT = %d\n", Byzance::_normal_broker_port);

	/*
	 * MQTT USERNAME + PASSWORD READ
	 */

	static char mqtt_username[64];
	static char mqtt_password[64];

	_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_USERNAME, mqtt_username, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_USERNAME);
	_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PASSWORD, mqtt_password, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PASSWORD);

	//if((mqtt_username[0] == 0x00)||(mqtt_username[0] == 0xFF)) return BYZANCE_MQTT_CREDENTIAL_ERROR;
	//if((mqtt_password[0] == 0x00)||(mqtt_password[0] == 0xFF)) return BYZANCE_MQTT_CREDENTIAL_ERROR;

	Byzance::_normal_broker_username = mqtt_username;
	Byzance::_normal_broker_password = mqtt_password;

	ByzanceLogger::debug("Broker username = %s\n", Byzance::_normal_broker_username);
	ByzanceLogger::debug("broker password = %s\n", Byzance::_normal_broker_password);

	/*
	 * KOMUNIKCNI PROTOCOL
	 */
	Byzance::_pBus = new ProtocolBus(&Byzance::_extmem);
	Byzance::_pBus->attach_rx_finished(&callback_rx_finished);
	Byzance::_pBus->attach_tx_finished(&callback_tx_finished);
	Byzance::_pBus->attach_tx_failed(&callback_tx_failed);
	Byzance::_pBus->attach_overflow(&callback_overflow);
	Byzance::_pBus->attach_rx_long_data(&callback_rx_long_data);
	Byzance::_pBus->attach_rx_long_data_part(&callback_rx_long_part);
	Byzance::_pBus->attach_new_device_found(&callback_new_device_found);


	Byzance::_communicationThread = new Thread(osPriorityHigh, 4096);
    Byzance::_communicationThread->start(&Byzance::protocol_thread);

}



Byzance_Err_TypeDef Byzance::connect() {

	Byzance::_incomming_mqtt_buffer = new MqttBuffer;
	Byzance::_outcomming_mqtt_buffer = new MqttBuffer;

	/*
	 * MQTT THREAD
	 */
    Byzance::_mqttThread = new Thread(osPriorityLow, 12000);
    Byzance::_mqttThread->start(&Byzance::mqtt_thread);

    /*
    Byzance::_httpThread = new Thread(osPriorityLow, 4096);
    Byzance::_httpThread->start(&Byzance::http_thread);
    */

    return BYZANCE_OK;
}


/*
void Byzance::attach_new_device(void (*function)(char *)) {
	//Byzance::_pBus->AttachNewDevFound(function);
	ByzanceLogger::debug("[Byzance::attach_new_device] \n", );
}
*/

void Byzance::mqtt_send_init_state() {
    char 				buffer[MQTT_MAX_SINGLE_BUFF];
    message_struct 		msg;

    snprintf(buffer, MQTT_MAX_TOPIC_SIZE, "yoda_%s/command_out/init_state", Byzance::_fullID);
	msg.topic = buffer;
	snprintf(buffer, MQTT_MAX_PAYLOAD_SIZE, "BUILD_ID=%s\n", TOSTRING(__BUILD_ID__));
	msg.payload = buffer;
    _outcomming_mqtt_buffer->add_message(msg);
}

void Byzance::digital_output_set_value(const char *name, bool value) {
    char 				buffer[MQTT_MAX_SINGLE_BUFF];
    message_struct 		msg;

    snprintf(buffer, MQTT_MAX_TOPIC_SIZE, "yoda_%s/digital_out/%s", Byzance::_fullID, name);
	msg.topic = buffer;
	snprintf(buffer, MQTT_MAX_PAYLOAD_SIZE, (value ? "1" : "0"));
	msg.payload = buffer;
    _outcomming_mqtt_buffer->add_message(msg);
}

void Byzance::analog_output_set_value(const char *name, float value) {
    char 				buffer[MQTT_MAX_SINGLE_BUFF];
    message_struct 		msg;

    snprintf(buffer, MQTT_MAX_TOPIC_SIZE, "yoda_%s/analog_out/%s", Byzance::_fullID, name);
	msg.topic = buffer;
	snprintf(buffer, MQTT_MAX_PAYLOAD_SIZE, "%f", value);
	msg.payload = buffer;
    _outcomming_mqtt_buffer->add_message(msg);
}

void Byzance::message_output_set_value(const char *name, ByzanceSerializer* serializer) {
	char 				buffer[MQTT_MAX_SINGLE_BUFF];
	message_struct 		msg;
	snprintf(buffer, MQTT_MAX_TOPIC_SIZE, "yoda_%s/message_out/%s", Byzance::_fullID, name);
	msg.topic = buffer;
	msg.payload.assign(serializer->getValue(), serializer->getValueLen());
	_outcomming_mqtt_buffer->add_message(msg);

	BYZANCE_UNUSED_ARG(serializer);
}



// protected:
void Byzance::mqtt_thread() {

	int rc;
	int rc2;

	/*
	 * ETHERNET - CREATE
	 * tohle by se mělo vytvořit jenom jednou
	 */
	if(Byzance::_eth == NULL){
		Byzance::_eth = new EthernetInterface();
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
		rc = Byzance::_eth->connect();
		if(rc){
			#if ENABLE_COMMUNICATION_THREAD_MESSAGES
			ByzanceLogger::debug("ethernet: connect failed (err=%d)\n", rc);
			#endif
			do{
				#if ENABLE_COMMUNICATION_THREAD_MESSAGES
				ByzanceLogger::debug("ethernet: disconnecting\n");
				#endif
				rc2 = Byzance::_eth->disconnect();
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
    	if(Byzance::_socket==NULL){
			Byzance::_socket = new MQTTSocket(Byzance::_eth);
			#if ENABLE_COMMUNICATION_THREAD_MESSAGES
			ByzanceLogger::debug("socket: >>> created\n");
			#endif
    	}

    	if((Byzance::_socket->isConnected())){

			#if ENABLE_COMMUNICATION_THREAD_MESSAGES
			ByzanceLogger::debug("socket: is connected\n");
			#endif

	    	/*
	    	 * CREATE CLIENT
	    	 */
			if(Byzance::_client==NULL){
				Byzance::_client = new MQTT::Client<MQTTSocket, Countdown, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>(*Byzance::_socket, 15000);
				#if ENABLE_COMMUNICATION_THREAD_MESSAGES
				ByzanceLogger::debug("client: created\n");
				#endif
			}

			if (Byzance::_client->isConnected()) {

				#if ENABLE_COMMUNICATION_THREAD_MESSAGES
				ByzanceLogger::debug("client: is connected\n");
				#endif

				uint32_t buffer_size;
				char rc;

				/*
				 * VYŘIZOVÁNÍ NEODESLANÝCH ZPRÁV
				 */
				rc = _outcomming_mqtt_buffer->size(&buffer_size);
				ByzanceLogger::info("... outcomming rc=%d, size=%d\n", rc, buffer_size);

				while((rc==MQTT_BUFFER_OK)&&(buffer_size>0)){
					ByzanceLogger::info(">>> Vyrizuju odchozi MQTT zpravu\n");

					message_struct msg;
					_outcomming_mqtt_buffer->get_message(&msg);

					Byzance::_client->publish(msg.topic.c_str(), (char*)msg.payload.c_str(), msg.payload.length(), MQTT::QOS1);

					rc = _outcomming_mqtt_buffer->size(&buffer_size);
				}


				/*
				 * VYŘIZOVÁNÍ PŘIJATÝCH ZPRÁV
				 */
				rc = _incomming_mqtt_buffer->size(&buffer_size);
				ByzanceLogger::info("... incomming rc=%d, size=%d\n", rc, buffer_size);

				while((rc==MQTT_BUFFER_OK)&&(buffer_size>0)){
					ByzanceLogger::info(">>> Vyrizuju prichozi MQTT zpravu\n");

					message_struct msg;
					_incomming_mqtt_buffer->get_message(&msg);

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

					rc = _incomming_mqtt_buffer->size(&buffer_size);
				}

				/*
				 * CLIENT YIELD, kde si MQTT klient přijme a vyblije svoje věci
				 */
				rc = Byzance::_client->yield(100);

				// docasne, aby to nespadlo po shozeni klienta
				//Thread::wait(100);

			} else {

				#if ENABLE_COMMUNICATION_THREAD_MESSAGES
				ByzanceLogger::debug("client: is disconnected\n");
				#endif

				// pomale blikani ledkou == odpojeno
				Byzance::_sysLedSpeed = 5;

				ByzanceLogger::info("YODA IP Address\t= %s\n", Byzance::_eth->get_ip_address());
				Byzance::_macAddress = (char*)Byzance::_eth->get_mac_address();
				ByzanceLogger::info("YODA MAC Address\t= %s\n", Byzance::_macAddress);
				ByzanceLogger::info("YODA 24B FULL ID\t= %s\n", Byzance::_fullID);
				//ByzanceLogger::info("BROKER IP:PORT\t= %s:%d\n", hostname, port);

				static char clientId[MQTT_MAX_TOPIC_SIZE];
				snprintf(clientId, sizeof(clientId), "yoda_%s", Byzance::_fullID);

				// MQTT Connect
				MQTTPacket_connectData connect_data = MQTTPacket_connectData_initializer;
				connect_data.MQTTVersion = 3;
				connect_data.clientID.cstring = (char *)clientId;
				connect_data.username.cstring = Byzance::_normal_broker_username;
				connect_data.password.cstring = Byzance::_normal_broker_password;
				connect_data.keepAliveInterval = 15;

				#if ENABLE_COMMUNICATION_THREAD_MESSAGES
				ByzanceLogger::debug("client: connecting to broker\n");
				#endif

				rc = Byzance::_client->connect(connect_data);
				if(rc){

					#if ENABLE_COMMUNICATION_THREAD_MESSAGES
					ByzanceLogger::debug("client: connect to broker failed (err=%d)\n", rc);
					#endif

					// disconnect nepomaha, protoze pokud spadne Homer,
					// tak disconnect MQTT zprava nikdy neprijde Homerovi a vyhazuje chybu

					// je treba znicit instanci clienta a pod nim i instanci socketu
					delete(Byzance::_client);
					Byzance::_client = NULL;

					delete(Byzance::_socket);
					Byzance::_socket = NULL;

				} else {

					#if ENABLE_COMMUNICATION_THREAD_MESSAGES
					ByzanceLogger::info("client: >>> connected\n");
					#endif

					/*
					 * MQTT SUBSCRIBE
					 */
					YodaG2SubscribeMQTT::subscribe();

					#if ENABLE_COMMUNICATION_THREAD_MESSAGES
					ByzanceLogger::info("client: >>> subscribed\n");
					#endif

					Byzance::mqtt_send_init_state();

					_sysLedSpeed = 1;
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
			ByzanceLogger::debug("socket: connecting to %s:%d\n", Byzance::_normal_broker_ip, Byzance::_normal_broker_port);
			#endif

			rc = Byzance::_socket->connect(const_cast<char*>(Byzance::_normal_broker_ip), Byzance::_normal_broker_port);
			if(rc){

				// pokud se nepodari pripojit socket, nepomuze disconnect a connect
				// musi se aktualni instance znicit
				// v dalsim kole vlakna se detekuje, ze instance neni vytvorena a vytvori se

				delete(Byzance::_socket);
				Byzance::_socket = NULL;

				Thread::wait(200);
			} else {
				#if ENABLE_COMMUNICATION_THREAD_MESSAGES
				ByzanceLogger::debug("socket: >>> CONNECTED TO %s:%d\n", Byzance::_normal_broker_ip, Byzance::_normal_broker_port);
				#endif
			}

    	}

    }
}

void Byzance::led_sys_thread() {

#if ENABLE_LED_SYS

    Byzance::_ledSys->period(0.005f);
	while(true) {
		for(float p = 0.0f; p < 1.0f; p += 0.05f) {
			*Byzance::_ledSys = p;
			Thread::wait(Byzance::_sysLedSpeed*10);
		}
		for(float p = 1.0f; p > 0.0f; p -= 0.05f) {
			*Byzance::_ledSys = p;
			Thread::wait(Byzance::_sysLedSpeed*10);
		}
	}

#else
	while(1){
		ledRed = !ledRed;
		Thread::wait(100);
	}
#endif

}

/**
 * State machine cele komunikace.
 * Vlakno je volano podle volby cekaci doby Thread::wait(50);, po vetsinu casu vlakno spi.
 * https://developer.mbed.org/questions/4632/Keeping-a-thread-object-alive-without-sp/
 */
void Byzance::protocol_thread(){
	Byzance::_pBus->run();
}

void Byzance::http_thread() {

    //listening for http GET request
	YodaG2HttpServer::run();

}

/*
void Byzance::mqtt_digital_inputs_message_arrived(MQTT::MessageData& md) {
    MQTT::Message &message = md.message;
    ByzanceLogger::debug("Message arrived: qos %d, retained %d, dup %d, packetid %d\n", message.qos, message.retained, message.dup, message.id);
    ByzanceLogger::debug("Topic %.*s\n", md.topicName.lenstring.len, (char*) md.topicName.lenstring.data);
    ByzanceLogger::debug("Payload %.*s\n", message.payloadlen, (char*)message.payload);

    string topicName((char*) md.topicName.lenstring.data, md.topicName.lenstring.len);

    string name = topicName.substr(topicName.rfind("/") + 1);

    ByzanceLogger::debug("name=%s\n", name.c_str());

    char firstPayloadChar = ((char*)message.payload)[0];
    ByzanceLogger::debug("firstPayloadChar=%c\n", firstPayloadChar);

    bool val = !(firstPayloadChar == '0' || firstPayloadChar == 'f' || firstPayloadChar == 'F');

    for(unsigned int i=0; i<ByzanceCore::_digitalInputs->size(); ++i) {
        if (strcmp((*ByzanceCore::_digitalInputs)[i].get_name(), name.c_str()) == 0) {
            (*ByzanceCore::_digitalInputs)[i].call(val);
        }
    }
}
*/

/*
void Byzance::mqtt_analog_inputs_message_arrived(MQTT::MessageData& md) {
    MQTT::Message &message = md.message;
    ByzanceLogger::debug("Message arrived: qos %d, retained %d, dup %d, packetid %d\n", message.qos, message.retained, message.dup, message.id);
    ByzanceLogger::debug("Topic %.*s\n", md.topicName.lenstring.len, (char*) md.topicName.lenstring.data);
    ByzanceLogger::debug("Payload %.*s\n", message.payloadlen, (char*)message.payload);

    string topicName((char*) md.topicName.lenstring.data, md.topicName.lenstring.len);

    string name = topicName.substr(topicName.rfind("/") + 1);

    ByzanceLogger::debug("name=%s\n", name.c_str());

    char value[MQTT_MAX_TOPIC_SIZE];
    strncpy(value, (char*)message.payload, message.payloadlen);
    value[message.payloadlen] = '\0';

    float val = atof(value);

    ByzanceLogger::debug("val=%f\n", val);

    for(unsigned int i=0; i<ByzanceCore::_analogInputs->size(); ++i) {
        if (strcmp((*ByzanceCore::_analogInputs)[i].getName(), name.c_str()) == 0) {
            (*ByzanceCore::_analogInputs)[i].call(val);
        }
    }
}
*/

/*
void Byzance::mqtt_message_inputs_message_arrived(MQTT::MessageData& md) {
    MQTT::Message &message = md.message;
    ByzanceLogger::debug("Message arrived: qos %d, retained %d, dup %d, packetid %d\n", message.qos, message.retained, message.dup, message.id);
    ByzanceLogger::debug("Topic %.*s\n", md.topicName.lenstring.len, (char*) md.topicName.lenstring.data);
    ByzanceLogger::debug("Payload %.*s\n", message.payloadlen, (char*)message.payload);

    string topicName((char*) md.topicName.lenstring.data, md.topicName.lenstring.len);

    string name = topicName.substr(topicName.rfind("/") + 1);

    ByzanceLogger::debug("name=%s\n", name.c_str());

    for(unsigned int i=0; i<ByzanceCore::_messageInputs->size(); ++i) {
        if (strcmp((*ByzanceCore::_messageInputs)[i].get_name(), name.c_str()) == 0) {
            ByzanceParser* bp = new ByzanceParser((char*)message.payload, message.payloadlen);
            (*ByzanceCore::_messageInputs)[i].call(bp);
            delete bp;
        }
    }
}
*/

/*
 * Do tohoto callbacku skáče program automaticky, pokud něco přijde do jednoho z topiců viz níže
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
 * Processing zprávy se pak dělá jindy, až má vlákno čas.
 */
void Byzance::mqtt_packet_received(MQTT::MessageData& md) {

	ByzanceLogger::info("message: arrived\n");
	ByzanceLogger::debug("message: qos %d, retained %d, dup %d, packetid %d\n", md.message.qos, md.message.retained, md.message.dup, md.message.id);

	std::size_t pos;
	string topic_pomocny;

	topic_pomocny.assign((char*)md.topicName.lenstring.data, md.topicName.lenstring.len);

	// najde první lomítko
	pos=topic_pomocny.find("/");
	if (pos!=std::string::npos){
		message_struct msg;

		msg.topic = topic_pomocny.substr(pos+1);
		msg.payload.assign((char*)md.message.payload, md.message.payloadlen);

		ByzanceLogger::debug("message: topic=%s\n", msg.topic.c_str());

		int rc;
		rc = _incomming_mqtt_buffer->add_message(msg);
		if(rc){
			ByzanceLogger::debug("message: error while saving (code=%d)\n", rc);
		} else {
			ByzanceLogger::debug("message: added successfully\n", rc);
		}
	}
}

/*
 * V této funkci se zpracovávají všechny zprávy z topiců
 *
 * - command_in
 * - settings_in
 * - info_in
 *
 * Protože v těchto topicích očekávám data ve formě JSONu
 */
void Byzance::mqtt_process_incomming_json(message_struct *msg){

		// odchozí topic
		string outcomming_topic_name;
		outcomming_topic_name+="yoda_";
		outcomming_topic_name+=Byzance::_fullID;
		outcomming_topic_name+="/";

		// příchozí data jsou zatím neurčitého typu
		// později zvaliduju, jestli je to JSON objekt
		picojson::value json_data_incomming;

		// odchozí data budou typu JSON objekt
		picojson::object json_object_outcomming;
		json_object_outcomming["type"] = picojson::value("response");

		// z příchozího payloadu si udělám string
		string payload_incomming;
		payload_incomming = msg->payload;

		/*****************************************************
		 *
		 *     VALIDACE PŘÍCHOZÍCH DAT
		 *
		 *****************************************************/

		// zvaliduju příchozí data, jestli jsou JSON libovolného typu
		string err = picojson::parse(json_data_incomming, payload_incomming);

		// validace proběhla bez problémů, je to JSON
		if(err.empty()){

			// příchozí JSON je typu OBJEKT
			if (json_data_incomming.is<picojson::object>()) {

				// volitelně vypíše JSON objekt do konzole
				#if ENABLE_JSON_CONSOLE
				ByzanceLogger::debug("************************************\n");
				ByzanceLogger::debug("* Incomming JSON:\n");
				const picojson::object& o = json_data_incomming.get<picojson::object>();
				for (picojson::object::const_iterator i = o.begin(); i != o.end(); ++i) {
					ByzanceLogger::debug("* %s - %s\n", i->first.c_str(), i->second.to_str().c_str());
				}
				ByzanceLogger::debug("************************************\n");
				#endif

				// zkontroluju, jestli je přítomen povinný label messageId
				if(json_data_incomming.contains("messageId")){

					/*****************************************************
					 *
					 *     PŘÍCHOZÍ DATA JSOU ZVALIDOVÁNA, MŮŽU JE ZPRACOVAT
					 *
					 *****************************************************/

					// vložím od ochozího jsonu stejný messageId, jako je příchozí messageId
					json_object_outcomming["messageId"] = picojson::value(json_data_incomming.get("messageId").get<string>().c_str());

					// vyrobím si z příchozího topicu string
					// příchozí topic vypadá nějak takto:
					// yoda_002600513533510B34353732/command_in/upload/start
					string topic_incomming;
					topic_incomming = msg->topic;

					std::size_t pos;
					string subtopic;

					// command_in
					pos=topic_incomming.find("command_in/");
					if (pos!=std::string::npos){
						subtopic = topic_incomming.substr(pos + strlen("command_in/"));

						outcomming_topic_name+="command_out/";
						outcomming_topic_name+=subtopic;

						YodaG2Commands::process(json_data_incomming, json_object_outcomming, subtopic);
					}

					// settings_in
					pos=topic_incomming.find("settings_in/");
					if (pos!=std::string::npos){
						subtopic = topic_incomming.substr(pos + strlen("settings_in/"));

						outcomming_topic_name+="settings_out/";
						outcomming_topic_name+=subtopic;

						YodaG2Settings::process(json_data_incomming, json_object_outcomming, subtopic);
					}

					// info_in
					pos=topic_incomming.find("info_in/");
					if (pos!=std::string::npos){
						subtopic = topic_incomming.substr(pos + strlen("info_in/"));

						outcomming_topic_name+="info_out/";
						outcomming_topic_name+=subtopic;

						YodaG2Info::process(json_data_incomming, json_object_outcomming, subtopic);
					}

				// incomming json doesn't contain label messageId
				} else {
					ByzanceLogger::error("*** ERROR: missing messageId\n");
					json_object_outcomming["status"] = picojson::value("error");
					json_object_outcomming["error"] = picojson::value("missing label messageId");
				}

			// incomming json isn't object
			} else {
				ByzanceLogger::error("*** ERROR: incomming JSON isn't object\n");
				json_object_outcomming["status"] = picojson::value("error");
				json_object_outcomming["error"] = picojson::value("json is't object");
			}

		// incomming json isn't valid
		} else {
			ByzanceLogger::error("*** ERROR: invalid JSON\n");
			json_object_outcomming["status"] = picojson::value("error");
			json_object_outcomming["error"] = picojson::value("invalid JSON");
		}

		/*****************************************************
		 *
		 *     SERIALIZACE ODPOVĚDI
		 *
		 *****************************************************/

		#if ENABLE_JSON_CONSOLE
		ByzanceLogger::debug("************************************\n");
		ByzanceLogger::debug("* Outcomming JSON:\n");
		for (picojson::object::const_iterator i = json_object_outcomming.begin(); i != json_object_outcomming.end(); ++i) {
			ByzanceLogger::debug("* %s - %s\n", i->first.c_str(), i->second.to_str().c_str());
		}
		ByzanceLogger::debug("************************************\n");
		#endif

		static string str = picojson::value(json_object_outcomming).serialize();
		ByzanceLogger::debug("serialized len = %d\n", str.length());

		/*****************************************************
		 *
		 *     ODESLÁNÍ DO BROKERU
		 *
		 *****************************************************/
		if(!str.empty()){
			message_struct msg_out;
			msg_out.topic = outcomming_topic_name;
			msg_out.payload = str;
			_outcomming_mqtt_buffer->add_message(msg_out);
		} else {
			ByzanceLogger::error("ERROR: Serialized string is empty!!!\n");
		}

}

/*
 * V této funkci se zpracovávají všechny zprávy z topiců
 *
 * - analog_in
 * - digital_in
 * - message_in
 *
 * Protože v těchto topicích očekávám data v binární formě
 */
void Byzance::mqtt_process_incomming_data(message_struct *msg){

	// zjistí se, do jakého topicu zpráva patří a pošle se tam
	std::size_t pos;

	/******************************
	 *   DIGITAL_IN
	 ******************************/
	pos=msg->topic.find("digital_in/");
	if (pos!=std::string::npos){

		string digital_pin_name = msg->topic.substr(msg->topic.rfind("/") + 1);

		ByzanceLogger::debug("name=%s\n", digital_pin_name.c_str());

		char digital_pin_value = msg->payload.at(0);
		ByzanceLogger::debug("firstPayloadChar=%c\n", digital_pin_value);

		bool val = !(digital_pin_value == '0' || digital_pin_value == 'f' || digital_pin_value == 'F');

		for(unsigned int i=0; i<ByzanceCore::_digitalInputs->size(); ++i) {
			if (strcmp((*ByzanceCore::_digitalInputs)[i].get_name(), digital_pin_name.c_str()) == 0) {
				(*ByzanceCore::_digitalInputs)[i].call(val);
			}
		}
	}

	/******************************
	 *   ANALOG_IN
	 ******************************/
	pos=msg->topic.find("analog_in/");
	if (pos!=std::string::npos){
		string name = msg->topic.substr(msg->topic.rfind("/") + 1);

		ByzanceLogger::debug("name=%s\n", name.c_str());

		float val = atof(msg->payload.c_str());
		ByzanceLogger::debug("val=%f\n", val);

		for(unsigned int i=0; i<ByzanceCore::_analogInputs->size(); ++i) {
			if (strcmp((*ByzanceCore::_analogInputs)[i].getName(), name.c_str()) == 0) {
				(*ByzanceCore::_analogInputs)[i].call(val);
			}
		}
	}

	/******************************
	 *   MESSAGE_IN
	 ******************************/
	pos=msg->topic.find("message_in/");
	if (pos!=std::string::npos){
		string name = msg->topic.substr(msg->topic.rfind("/") + 1);

		ByzanceLogger::debug("name=%s\n", name.c_str());

		for(unsigned int i=0; i<ByzanceCore::_messageInputs->size(); ++i) {
			if (strcmp((*ByzanceCore::_messageInputs)[i].get_name(), name.c_str()) == 0) {
				ByzanceParser* bp = new ByzanceParser((char*)msg->payload.data(), msg->payload.length());
				(*ByzanceCore::_messageInputs)[i].call(bp);
				delete bp;
			}
		}
	}
}

/*
 * Do tohoto callbacku skáče program automaticky, pokud něco přijde do topicu
 * - debug_in
 */
/*
void Byzance::mqtt_debug_arrived(MQTT::MessageData& md) {

	MQTT::Message &message = md.message;

	// příchozí data si převedu na stringy
	string incomming_topic_name((char*) md.topicName.lenstring.data, md.topicName.lenstring.len);
	string incomming_payload((char*) message.payload, message.payloadlen);

    char response_topic_name[MQTT_MAX_TOPIC_SIZE];
	char response_payload[MQTT_MAX_PAYLOAD_SIZE];

	// defaultní odchozí payload je OK
	sprintf(response_payload,"ok");

	snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/debug_out", Byzance::_fullID);
	Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);
}
*/

/*
 * Do tohoto callbacku budou chodit vsechny zpravy z topicu yodaxxxx/device_in/device_address
 */
void Byzance::mqtt_device_topic(MQTT::MessageData& md) {

	string device_fullID;
	int res;

	MQTT::Message &message = md.message;

	// příchozí topic
	// na druhé úrovni topic name je fullID koncového device
	string incomming_topic_name((char*) md.topicName.lenstring.data, md.topicName.lenstring.len);

	// načte druhý a třetí level topicu do proměnné
	res = get_subtopic(incomming_topic_name, device_fullID, 2);
	if(!res){
		// v teto chvíli je v device_fullID ulozeno device ID
		ByzanceLogger::debug("==device_fullID=%s incomming topic==\n", device_fullID.c_str());

		string incomming_payload((char*) message.payload, message.payloadlen);
		ByzanceLogger::debug("XXX: %s\n", incomming_payload.c_str());


		uint8_t result_data[MQTT_MAX_PACKET_SIZE];
		uint16_t result_data_len;

		convert_mqtt_to_protocol(result_data, &result_data_len, (char*)incomming_topic_name.c_str(), incomming_topic_name.length(), (char*)incomming_payload.c_str(), incomming_payload.length());

		// Necham to odeslat pres protokol.
		Byzance::device_outcomming_message((char*)device_fullID.c_str(), result_data, result_data_len);
	} else {
		// v teto chvíli neni v device_fullID ulozeno nic
		// muze to byt napr. kvuli tomu, ze v topicu vubec nebylo uvedeno
		ByzanceLogger::debug("device_fullID=error");
	}
}


/*
 * Do tohoto callbacku skoci program, pokud je serializovana MQTT zprava pro Device a ceka na odeslani do Device
 */
void Byzance::device_outcomming_message(char* fullID, uint8_t* msg, uint32_t len){
	uint16_t usShortId;

	ByzanceLogger::debug("[MQTT] Full ID=%s, payload_len=%d\n", fullID, len);

	ByzanceLogger::log("DEVICE CALLBACK (IN)\n");
	/*ByzanceLogger::debug("YYY: ", msg);

	for(uint16_t i = 0; i < len; i++){
		ByzanceLogger::debug("%c, ", msg[i]);
	}
	ByzanceLogger::debug("\n");*/

	if(fullID == NULL){
		return;
	}

	usShortId = _pBus->get_dev_list()->get_short_id(fullID);
	Byzance::_pBus->send_data(msg, len, usShortId);

}


/**
 * Do tohoto callbacku skoci program, pokud prisla zprava z Device do Yody a je treba ji serializovat do MQTT syntaxe a poslat brokerovi
 *
 * @param fullID 	FullID device, od ktereho zprava prisla.
 * @param data 		Data prijmuta od device, obsahuji zakodovanou MQTT zprravu.
 */
void Byzance::device_incomming_message(char* fullID, uint8_t* data){
    char 				result_topic_name[MQTT_MAX_TOPIC_SIZE], pretopic_name[MQTT_MAX_TOPIC_SIZE];
	char 				result_payload[MQTT_MAX_PAYLOAD_SIZE];
	uint16_t 			result_topic_len, result_payload_len;
    message_struct 		msg;


	// Pretvorim zpravu z protokolu do MQTT podoby a pripojim pocatecni cast MQTT topicu
	snprintf(pretopic_name, MQTT_MAX_TOPIC_SIZE, "yoda_%s/device_out/%s/", Byzance::_fullID, fullID); 		// Prvni cast topicu
	convert_protocol_to_mqtt(result_topic_name, &result_topic_len, result_payload, &result_payload_len, data, pretopic_name);

	ByzanceLogger::log((const char*)"[Byzance::device_incomming_message] full_id=%s\n\r",fullID);
	ByzanceLogger::log((const char*)"[Byzance::device_incomming_message] result_topic_name=%s (%d), result_payload_len=%d\n\r",result_topic_name, result_topic_len, result_payload_len);



	// Predani dat do MQTT bufferu.
	msg.topic.assign(result_topic_name, result_topic_len);
	msg.payload.assign(result_payload, result_payload_len);
    _outcomming_mqtt_buffer->add_message(msg);
}



void Byzance::connected_device(char *fullID) {

	// zareportuje do terminálu
	ByzanceLogger::info(">>>>>>>> New Device %s\n", fullID);

	// vyrobí JSON s povinnýma labelama
	picojson::object json_object_outcomming;
	json_object_outcomming["type"] = picojson::value("report");
	json_object_outcomming["device"] = picojson::value(fullID);
	json_object_outcomming["status"] = picojson::value("connected");

	// vyrobí topic name, do kterého to zareportuje
	string response_topic_name;
	response_topic_name+="yoda_";
	response_topic_name+=Byzance::_fullID;
	response_topic_name+="/report_out/device";

	// serializuje a odešle do brokeru
	string str = picojson::value(json_object_outcomming).serialize();
	Byzance::_client->publish((char*)response_topic_name.c_str(), (char*)str.c_str(), str.length(), MQTT::QOS1);
}



void Byzance::callback_rx_finished(void){
	BUSDBG_CB((const char*)"[Byzance::callback_rx_finished] data_len=%03dB, src short_id=%d ,src full_id=%s\n\r", _pBus->get_rx_data_len(), _pBus->get_src_short_id(), _pBus->get_dev_list()->get_full_id(_pBus->get_src_short_id()));

	BUSDBG_CB((const char*)"Vypis dat po bytech:\n");
	for(uint16_t i = 0; i < _pBus->get_rx_data_len(); i++){
		BUSDBG_CB((const char*)"%c,", _pBus->get_rx_data()[i]);
	}
	BUSDBG_CB((const char*)"%\n\r");

	// Zavolam si obsluhu MQTT a predam od device prijata data.
	Byzance::device_incomming_message(_pBus->get_dev_list()->get_full_id(_pBus->get_src_short_id()), _pBus->get_rx_data());

	// Smazu flag, tzn. data jsem si vyzvedl.
	_pBus->clear_rx_flag();
}

void Byzance::callback_tx_finished(void){
	BUSDBG_CB((const char*)"***** bus_callback_tx_finished - ALL SEND.\n\r");
}

void Byzance::callback_rx_long_data(void){
	BUSDBG_CB((const char*)"***** bus_callback_rx_long_data\n\r");
}

void Byzance::callback_rx_long_part(void){
	BUSDBG_CB((const char*)"***** bus_callback_rx_long_part - data available Callback = %03dB.\n\r", _pBus->get_rx_data_len());

	for(uint16_t i = 0; i < _pBus->get_rx_data_len(); i++){
		BUSDBG_CB((const char*)"%c,", _pBus->get_rx_data()[i]);
	}
	BUSDBG_CB((const char*)"%\n\r");

	// Smazu flag, tzn. data jsem si vyzvedl.
	_pBus->clear_rx_flag();
}

void Byzance::callback_overflow(void){
	BUSDBG_CB((const char*)"***** bus_callback_overflow\n\r");
}


void Byzance::callback_tx_failed(void){
	BUSDBG_CB((const char*)"***** bus_callback_tx_failed\n\r");
}


void Byzance::callback_new_device_found(char * pcFullID){
	BUSDBG_CB((const char*)"***** callback_new_device_found: FULL ID = %s\n\r", pcFullID);
}


#endif
