#if defined(TARGET_BYZANCE_YODAG2)

#include "ByzanceLogger.h"
#include "ByzanceCore.h"
#include "Byzance_YODAG2.h"
#include "ByzanceMacros.h"

#include "extmem_config.h"
#include "intmem_config.h"

//#include "DevList.h"

#include "ProtocolDefinitions.h"
#include "SerialProtocol.h"
#include "WirelessProtocol.h"
#include "Protocol.h"
#include "CommunicationInterface.h"

#include "support_functions.h"

/*
 * MQTT callback functions
 */
#include "YodaG2Commands.h"
#include "YodaG2Settings.h"
#include "YodaG2Info.h"
#include "YodaG2Device.h"

//#define ENABLE_ETH_CONNECTION

MQTTEthernet                                                                                *Byzance::_ipstack;
MQTT::Client<MQTTEthernet, Countdown, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>      *Byzance::_client;
Thread                                                                                      *Byzance::_mqttThread;
Thread                                                                                      *Byzance::_httpThread;
Thread                                                                                      *Byzance::_ledSysThread;
Thread                                                                                      *Byzance::_communicationThread;
char                                                                                        *Byzance::_macAddress;
char                                                                                        *Byzance::_fullID;

ExtMem	                                                        							*Byzance::_extmem;
PwmOut 																						*Byzance::_ledSys;
uint8_t 																					Byzance::_sysLedSpeed = 5;


SerialProtocol 		*Byzance::_pBus;
//WirelessProtocol	*Byzance::_pBus;
DevList				*Byzance::_dev_list;

int16_t 			sMyShortId = SHORT_ID_YODA;	// Device short ID
DigitalIn			bus_de(Y02);					// BUS_DIR a BUS_DE piny jsou spojeny, aby se neovlivnovaly, je jeden v High Z

//SerialProtocol 		Bus2(X11, X09, 115200, X01, &usMyShortId);	// cokoli na liste
//FIXME odkomentovat WirelessProtocol	Wrls(Y17, Y14, Y16, Y15, Y11, Y19, Y08, Y10, Y12, Y18);	// YODA


/*
#if !defined(DEBUG)
    #define DEBUG(...) {}
#endif
*/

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

	ByzanceLogger::debug("pokus 1\n");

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

	ByzanceLogger::debug("pokus 2\n");

	/*
	 * SYS LED
	 */
	Byzance::_ledSys = new PwmOut(LED_SYS);
	Byzance::_sysLedSpeed = 5;
	Byzance::_ledSysThread = new Thread(osPriorityLow, 1024);
	Byzance::_ledSysThread->start(&Byzance::led_sys_thread);

	ByzanceLogger::debug("pokus 3\n");

	/*
	 * EXTMEM INIT
	 */
	external_spiflash spi_settings;
	spi_settings.speed	 		= 84000000;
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

	ByzanceLogger::debug("pokus 4\n");

	/*
	 * SERIAL PROTOCOL
	 */
	Byzance::_pBus = new SerialProtocol(Y05, Y04, 115200, Y03, &sMyShortId);	// Y3 = dir yoda + exp. board
	ByzanceLogger::debug("pokus 4.1\n");
	Byzance::_dev_list = new DevList(Byzance::_extmem);
	ByzanceLogger::debug("pokus 4.2\n");
	Byzance::_pBus->AttachDevList(_dev_list);
	Byzance::_pBus->AttachExtMem(&Byzance::_extmem);
	Byzance::_pBus->AttachRxFinished(&BusRs485_CallbackRxFinished);
	Byzance::_pBus->AttachTxFinished(&BusRs485_CallbackTxFinished);
	Byzance::_pBus->AttachRxLongData(&BusRs485_CallbackRxLongData);
	Byzance::_pBus->AttachRxLongPart(&BusRs485_CallbackRxLongPart);
	Byzance::_pBus->AttachOverFlow(&BusRs485_CallbackOverFlow);
	Byzance::_pBus->AttachTxFailed(&BusRs485_CallbackTxFailed);

	ByzanceLogger::debug("pokus 5\n");

	/*
	 * WIRELESS PROTOCOL
	 */

	/*
	Byzance::_pBus = new WirelessProtocol(PC_3, PC_2, PB_10, PC_0, PE_4, PA_5, PE_3, PE_5, PC_13, PA_4, &sMyShortId);	// Y3 = dir yoda + exp. board
	Byzance::_dev_list = new DevList(Byzance::_extmem);
	Byzance::_pBus->AttachDevList(_dev_list);
	Byzance::_pBus->AttachExtMem(&Byzance::_extmem);
	Byzance::_pBus->AttachRxFinished(&BusWrls_CallbackRxFinished);
	Byzance::_pBus->AttachTxFinished(&BusWrls_CallbackTxFinished);
	Byzance::_pBus->AttachRxLongData(&BusWrls_CallbackRxLongData);
	Byzance::_pBus->AttachRxLongPart(&BusWrls_CallbackRxLongPart);
	Byzance::_pBus->AttachOverFlow(&BusWrls_CallbackOverFlow);
	Byzance::_pBus->AttachTxFailed(&BusWrls_CallbackTxFailed);
	*/

	/*
	 * COMMUNICATION THREADS
	 * TODO: možná se komunikace může časem přesunout až do connect()
	 * zatím connect() slouží jenom pro ethernet
	 */
    Byzance::_communicationThread = new Thread(osPriorityHigh, 4096);
    Byzance::_communicationThread->start(&Byzance::communication_state_machine_thread);

    ByzanceLogger::debug("pokus 6\n");

}

Byzance_Err_TypeDef Byzance::connect() {
	int rc;

#if ENABLE_ETH_CONNECTION

	/*
	 * MQTT THREAD
	 */
    Byzance::_mqttThread = new Thread(osPriorityLow, 16384);
    Byzance::_mqttThread->start(&Byzance::mqtt_thread);

#if ZATIM_NEPOTREBUJU


    Byzance::_httpThread = new Thread(osPriorityLow, 4096);
    Byzance::_httpThread->start(&Byzance::http_thread);

#endif
    _sysLedSpeed = 1;
#endif

    return BYZANCE_OK;
}

/*
void Byzance::mqtt_send_state() {
    char topicName[MQTT_MAX_TOPIC_SIZE];
    snprintf(topicName, sizeof(topicName), "yoda_%s/command_out/state", Byzance::_fullID);
    char payload[256];
    snprintf(payload, sizeof(payload), "BUILD_ID=%s\n", TOSTRING(__BUILD_ID__));
    ByzanceLogger::debug("Send message with payload=%s to topic=%s\n", payload, topicName);
    Byzance::_client->publish(topicName, payload, strlen(payload), MQTT::QOS1);
}
*/


void Byzance::attach_new_device(void (*function)(char *)) {
	Byzance::_pBus->AttachNewDevFound(function);
}


void Byzance::mqtt_send_init_state() {
    char topicName[MQTT_MAX_TOPIC_SIZE];
    snprintf(topicName, sizeof(topicName), "yoda_%s/command_out/init_state", Byzance::_fullID);
    char payload[256];
    snprintf(payload, sizeof(payload), "BUILD_ID=%s\n", TOSTRING(__BUILD_ID__));
    ByzanceLogger::debug("Send message with payload=%s to topic=%s\n", payload, topicName);
    Byzance::_client->publish(topicName, payload, strlen(payload), MQTT::QOS1);
}

void Byzance::digital_output_set_value(const char *name, bool value) {
    char topicName[MQTT_MAX_TOPIC_SIZE];
    snprintf(topicName, sizeof(topicName), "yoda_%s/digital_out/%s", Byzance::_fullID, name);
    ByzanceLogger::debug("Send message with payload=%d to topic=%s\n", value, topicName);
    Byzance::_client->publish(topicName, (void*)(value?"1":"0"), 1, MQTT::QOS1);
}

void Byzance::analog_output_set_value(const char *name, float value) {
    char topicName[MQTT_MAX_TOPIC_SIZE];
    snprintf(topicName, sizeof(topicName), "yoda_%s/analog_out/%s", Byzance::_fullID, name);
    char val[MQTT_MAX_TOPIC_SIZE];
    snprintf(val, sizeof(val), "%f", value);
    ByzanceLogger::debug("Send message with payload=%d to topic=%s\n", val, topicName);
    Byzance::_client->publish(topicName, val, strlen(val), MQTT::QOS1);
}

void Byzance::message_output_set_value(const char *name, ByzanceSerializer* serializer) {
    char topicName[MQTT_MAX_TOPIC_SIZE];
    snprintf(topicName, sizeof(topicName), "yoda_%s/message_out/%s", Byzance::_fullID, name);
    char* payload = serializer->getValue();
    ByzanceLogger::debug("Send message with payloadlen=%d to topic=%s\nPayload=", serializer->getValueLen(), topicName);
    for (int i = 0; i < serializer->getValueLen(); i++) {
        ByzanceLogger::debug("%02X ", payload[i]);
    }
    ByzanceLogger::debug("\n");
    Byzance::_client->publish(topicName, payload, serializer->getValueLen(), MQTT::QOS1);
}

// protected:
void Byzance::mqtt_thread() {

	int rc;


	/*
	 * IPSTACK CONNECT
	 */
	// this is blocking and takes few seconds to pass
	// TODO: dodělat této třídě zvlášť connect, který bude mít návratovou hodnotu, aby bylo možné zjistit, jestli se připojila
	// bez ní se to zkouší připojit, i když je linková vrstva odpojená a je to tomu úplně u prdele
	Byzance::_ipstack = new MQTTEthernet();

    while(true) {

    	if(Byzance::_ipstack->isConnected()){

			#if ENABLE_COMMUNICATION_THREAD_MESSAGES
			ByzanceLogger::debug("_ipstack->isConnected=1\n");
			#endif

			if (Byzance::_client->isConnected()) {

				#if ENABLE_COMMUNICATION_THREAD_MESSAGES
				ByzanceLogger::debug("_client->isConnected=1\n");
				#endif

				int rc = 0;
				rc = Byzance::_client->yield(1000);

				#if ENABLE_COMMUNICATION_THREAD_MESSAGES
				ByzanceLogger::debug("Yield state: %d\n", rc);
				#endif

			} else {

				#if ENABLE_COMMUNICATION_THREAD_MESSAGES
				ByzanceLogger::debug("_client->isConnected=0\n");
				#endif

				Thread::wait(1000);
			}
    	} else {

			#if ENABLE_COMMUNICATION_THREAD_MESSAGES
    		ByzanceLogger::debug("_ipstack->isConnected=0\n");
			#endif

    		//Byzance::_ipstack->reconnect();

			/*
			 * LINK CONNECTION
			 */
			#if ENABLE_COMMUNICATION_THREAD_MESSAGES
    		ByzanceLogger::debug("trying to connect...\n");
			#endif
			rc = Byzance::_ipstack->Connect(5000);
			// rc !=0 -> return failture
			if(rc){
				 ByzanceLogger::debug("_ipstack connect rc=%d\n", rc);
			// rc == 0 -> ipstack connect success
			} else {
				ByzanceLogger::debug("_ipstack connected sucessfully\n");

			    /*
			     * mqtt broker IP + port
			     */
			    char hostname[32];
			    char mqttIP[4];
			    int port;

			    _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_IP, mqttIP, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_IP);
			    _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PORT, &port, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PORT);

			    /*
			     * TODO: odkomentovat validaci IP adresy
			     */
			    //if((mqttIP[0]=0x00) && (mqttIP[1]=0x00) && (mqttIP[2]=0x00) && (mqttIP[3]=0x00)) return BYZANCE_IP_ERROR;
			    //if((mqttIP[0]=0xFF) && (mqttIP[1]=0xFF) && (mqttIP[2]=0xFF) && (mqttIP[3]=0xFF)) return BYZANCE_IP_ERROR;

			    //if((mqttPort == 0x00000000) || (mqttPort == 0xFFFFFFFF)) return BYZANCE_IP_ERROR;

			    sprintf(hostname, "%d.%d.%d.%d", mqttIP[0], mqttIP[1], mqttIP[2], mqttIP[3]);

				/*
				 * HOSTNAME+PORT CONNECTION
				 */
			    ByzanceLogger::debug("Connecting to %s:%d\n", hostname, port);
			    rc = Byzance::_ipstack->connect(const_cast<char*>(hostname), port);
			    // rc !=0 -> return failture
			    if(rc){
			        ByzanceLogger::debug("rc from TCP connect is %d\n", rc);
			    // rc == 0 -> ipstack hosname+ port connect success
			    } else {
			    	ByzanceLogger::debug("Connected to %s:%d\n", hostname, port);

			        Byzance::_macAddress = Byzance::_ipstack->getEth().getMACAddress();

			        static char full_id[32];
			        get_full_id(full_id);
			        Byzance::_fullID = full_id;

			    	/*
			    	 * mqtt broker user+pass
			    	 */

			        char mqtt_username[64];
			        char mqtt_password[64];

			        _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_USERNAME, mqtt_username, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_USERNAME);
			        _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PASSWORD, mqtt_password, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PASSWORD);

			        //if((mqtt_username[0] == 0x00)||(mqtt_username[0] == 0xFF)) return BYZANCE_MQTT_CREDENTIAL_ERROR;
			        //if((mqtt_password[0] == 0x00)||(mqtt_password[0] == 0xFF)) return BYZANCE_MQTT_CREDENTIAL_ERROR;

			        ByzanceLogger::info("YODA IP Address\t= %s\n", Byzance::_ipstack->getEth().getIPAddress());
			        ByzanceLogger::info("YODA MAC Address\t= %s\n", Byzance::_macAddress);
			        ByzanceLogger::info("YODA 24B FULL ID\t= %s\n", Byzance::_fullID);
			        //ByzanceLogger::info("BROKER IP:PORT\t= %s:%d\n", hostname, port);
			        ByzanceLogger::debug("BROKER username\t= %s\n", mqtt_username);
			        ByzanceLogger::debug("BROKER password\t= %s\n", mqtt_password);

			        Byzance::_client = new MQTT::Client<MQTTEthernet, Countdown, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>(*Byzance::_ipstack, 15000);


			        // Socket connect


			        static char clientId[MQTT_MAX_TOPIC_SIZE];
			        snprintf(clientId, sizeof(clientId), "yoda_%s", Byzance::_fullID);

			        // MQTT Connect
			        MQTTPacket_connectData data = MQTTPacket_connectData_initializer;
			        data.MQTTVersion = 3;
			        data.clientID.cstring = (char *)clientId;
			        data.username.cstring = mqtt_username;
			        data.password.cstring = mqtt_password;
			        if ((rc = Byzance::_client->connect(data)) != 0){
			            ByzanceLogger::debug("rc from MQTT connect is %d\n", rc);
			            //return BYZANCE_MQTT_CONNECTION_ERROR;
			        }

			        ByzanceLogger::info("MQTT connected\n");

			        /*
			         * Subscribe to DIGITAL subtopic
			         */
			        static char digitalInTopic[MQTT_MAX_TOPIC_SIZE];
			        snprintf(digitalInTopic, sizeof(digitalInTopic), "yoda_%s/digital_in/+", Byzance::_fullID);
			        ByzanceLogger::debug("Going subscribe topic %s\n", digitalInTopic);
			        if ((rc = Byzance::_client->subscribe(digitalInTopic, MQTT::QOS1, &Byzance::mqtt_digital_inputs_message_arrived)) != 0){
			            ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
			            //return BYZANCE_MQTT_SUBSCRIBE_ERROR;
			        }

			        /*
			         * Subscribe to ANALOG subtopic
			         */
			        static char analogInTopic[MQTT_MAX_TOPIC_SIZE];
			        snprintf(analogInTopic, sizeof(analogInTopic), "yoda_%s/analog_in/+", Byzance::_fullID);
			        ByzanceLogger::debug("Going subscribe topic %s\n", analogInTopic);
			        if ((rc = Byzance::_client->subscribe(analogInTopic, MQTT::QOS1, &Byzance::mqtt_analog_inputs_message_arrived)) != 0){
			            ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
			            //return BYZANCE_MQTT_SUBSCRIBE_ERROR;
			        }

			        /*
			         * Subscribe to MESSAGE subtopic
			         */
			        static char messageInTopic[MQTT_MAX_TOPIC_SIZE];
			        snprintf(messageInTopic, sizeof(messageInTopic), "yoda_%s/message_in/+", Byzance::_fullID);
			        ByzanceLogger::debug("Going subscribe topic %s\n", messageInTopic);
			        if ((rc = Byzance::_client->subscribe(messageInTopic, MQTT::QOS1, &Byzance::mqtt_message_inputs_message_arrived)) != 0){
			            ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
			            //return BYZANCE_MQTT_SUBSCRIBE_ERROR;
			        }

			        /*
			         * Používají se topicy command_in a command_out.
			         * Pokud do nějakého topicu něco pošlu a jsem do něho subscribovaný, tak mi to dojde zpátky.
			         * To úplně nechci, proto se subscribuju jenom do topicu command_in (z pohledu yody)
			         * a topic command_out nesubscribuju a v příslušném místě tam jenom nasypu odpověď.
			         */

			        /*
			         * Subscribe to COMMAND subtopic
			         */
			        static char commandTopic[MQTT_MAX_TOPIC_SIZE];
			        sprintf(commandTopic, "yoda_%s/command_in/#", Byzance::_fullID);
			        ByzanceLogger::debug("Going subscribe topic %s\n", commandTopic);
			        if ((rc = Byzance::_client->subscribe(commandTopic, MQTT::QOS1, &Byzance::mqtt_packet_process)) != 0){
			            ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
			            //return BYZANCE_MQTT_SUBSCRIBE_ERROR;
			        }

			        /*
			         * Subscribe to SETTINGS subtopic
			         */
			        static char settingsTopic[MQTT_MAX_TOPIC_SIZE];
			        snprintf(settingsTopic, sizeof(settingsTopic), "yoda_%s/settings_in/+", Byzance::_fullID);
			        ByzanceLogger::debug("Going subscribe topic %s\n", settingsTopic);
			        if ((rc = Byzance::_client->subscribe(settingsTopic, MQTT::QOS1, &Byzance::mqtt_packet_process)) != 0){
			            ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
			            //return BYZANCE_MQTT_SUBSCRIBE_ERROR;
			        }

			        /*
			         * Subscribe to INFO subtopic
			         */
			        static char infoTopic[MQTT_MAX_TOPIC_SIZE];
			        snprintf(infoTopic, sizeof(infoTopic), "yoda_%s/info_in/+", Byzance::_fullID);
			        ByzanceLogger::debug("Going subscribe topic %s\n", infoTopic);
			        if ((rc = Byzance::_client->subscribe(infoTopic, MQTT::QOS1, &Byzance::mqtt_packet_process)) != 0){
			            ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
			            //return BYZANCE_MQTT_SUBSCRIBE_ERROR;
			        }

			        /*
			         * Subscribe to DEBUG subtopic
			         */
			        static char debugTopic[MQTT_MAX_TOPIC_SIZE];
			        snprintf(debugTopic, sizeof(debugTopic), "yoda_%s/debug_in/#", Byzance::_fullID);
			        ByzanceLogger::debug("Going subscribe topic %s\n", debugTopic);
			        if ((rc = Byzance::_client->subscribe(debugTopic, MQTT::QOS1, &Byzance::mqtt_debug_arrived)) != 0){
			            ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
			            //return BYZANCE_MQTT_SUBSCRIBE_ERROR;
			        }

			        /*
			         * Subscribe to DEVICE subtopic
			         */
			        static char deviceTopic[MQTT_MAX_TOPIC_SIZE];
			        snprintf(deviceTopic, sizeof(deviceTopic), "yoda_%s/device_in/#", Byzance::_fullID);
			        ByzanceLogger::debug("Going subscribe topic %s\n", deviceTopic);
			        if ((rc = Byzance::_client->subscribe(deviceTopic, MQTT::QOS1, &Byzance::mqtt_device_topic)) != 0){
			            ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
			            //return BYZANCE_MQTT_SUBSCRIBE_ERROR;
			        }

			        ByzanceLogger::info("Subscribed to all topics\n");

			        Byzance::mqtt_send_init_state();
			    }

			}

    		Thread::wait(500);
    	}

        //ByzanceLogger::debug("Link= %d\n", Byzance::_ipstack->getEth().isLinked());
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
void Byzance::communication_state_machine_thread(){
	while(true){
		Byzance::_pBus->StateMachine();
		//ByzanceLogger::debug("State machine ready x.\n");
		Thread::wait(2);
	}
}

void Byzance::http_thread() {
    //listening for http GET request

    ByzanceLogger::debug("Going make HTTP server\n");

    TCPSocketServer svr;
    TCPSocketConnection client;

    bool serverIsListened = false;
    bool clientIsConnected = false;

    if(svr.bind(80)< 0) {
        ByzanceLogger::debug("tcp server bind failed.\n");
        return;
    } else {
        ByzanceLogger::debug("tcp server bind successed.\n");
        serverIsListened = true;
    }

    if(svr.listen(10) < 0) {
        ByzanceLogger::debug("tcp server listen failed.\n");
        return;
    } else {
        ByzanceLogger::debug("tcp server is listening...\n");
    }

    while (serverIsListened) {
        //blocking mode(never timeout)
        if(svr.accept(client)<0) {
            ByzanceLogger::debug("failed to accept connection.\n");
        } else {
            ByzanceLogger::debug("connection success!\nIP: %s\n",client.get_address());
            clientIsConnected = true;
            
            while(clientIsConnected) {
                char buffer[1024] = {};
                switch(client.receive(buffer, 1023)) {
                    case 0:
                        ByzanceLogger::debug("recieved buffer is empty.\n");
                        clientIsConnected = false;
                        break;
                    case -1:
                        ByzanceLogger::debug("failed to read data from client.\n");
                        clientIsConnected = false;
                        break;
                    default:
                        ByzanceLogger::debug("Recieved Data: %d\n\n%.*s\n",strlen(buffer),strlen(buffer),buffer);
                        if(buffer[0] == 'G' && buffer[1] == 'E' && buffer[2] == 'T' ) {
                            ByzanceLogger::debug("GET request incomming.\n");
                            if (buffer[3] == ' ' && buffer[4] == '/' && buffer[5] == 'b' && buffer[6] == 't' && buffer[7] == 'n' && buffer[8] == '1') {
                                char *responseHtml = (char *)"Button triggered.";
                                char echoHeader[256] = {};
                                sprintf(echoHeader,"HTTP/1.1 303 See Other\n\rLocation: /\n\rContent-Length: %d\n\rContent-Type: text\n\rConnection: Close\n\r\n\r",strlen(responseHtml));
                                client.send(echoHeader,strlen(echoHeader));
                                client.send(responseHtml,strlen(responseHtml));
                                clientIsConnected = false;
                                ByzanceLogger::debug("btn1 done.\n");
                                Byzance::digital_output_set_value("10", true);
                                Byzance::digital_output_set_value("10", false);
                            } else {
                                //setup http response header & data
                                char responseHtml[2048] = {};
                                sprintf(responseHtml,
                                    "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><title>Byznce Yoda G2</title></head>"
                                    "<body style=\"background-color: #159ab5; color: white; text-align: center; font-family: sans-serif; text-shadow: 0px 0px 7px #222;\">"
                                    "<h1 style=\"text-align: center; font-family: sans-serif;\">Byzance Yoda G2</h1>"
                                    "<a href=\"/btn1\" style=\"display: inline-block; width: 200px; height: 40px; background-color: seagreen; box-shadow: 0 0 10px #111; color: white; text-decoration: none; font-family: sans-serif; line-height: 40px; font-size: 22px;\">Klikni!</a>"
                                    "<br>"
                                    "<h2>Registred inputs:</h2>"
                                    "<table style=\"display:inline-block;\">");
                                for(unsigned int i=0; i<ByzanceCore::_digitalInputs->size(); ++i) {
                                    sprintf(responseHtml + strlen(responseHtml),
                                        "<tr><td style=\"text-align: right;\">Digital input %s =</td><td>%s</td></tr>",
                                        (*ByzanceCore::_digitalInputs)[i].get_name(),
                                        (*ByzanceCore::_digitalInputs)[i].get_last_value()?"<span style=\"color:lime;\">true</span>":"<span style=\"color:red;\">false</span>"
                                    );
                                }
                                for(unsigned int i=0; i<ByzanceCore::_analogInputs->size(); ++i) {
                                    sprintf(responseHtml + strlen(responseHtml),
                                        "<tr><td style=\"text-align: right;\">Analog input %s =</td><td><span style=\"color:pink;\">%f</span></td></tr>",
                                        (*ByzanceCore::_analogInputs)[i].getName(),
                                        (*ByzanceCore::_analogInputs)[i].getLastValue()
                                    );
                                }
                                sprintf(responseHtml + strlen(responseHtml),
                                    "</table>"
                                    "<h2>Request:</h2>"
                                    "<pre style=\"border: 1px solid black; background-color: #222; color: silver; display: inline-block; width: 50%%; overflow: scroll; text-align: left; padding: 10px; box-shadow: 0 0 10px #111;\">%s</pre>"
                                    "</body></html>",
                                    buffer);
                                char echoHeader[256] = {};
                                sprintf(echoHeader,"HTTP/1.1 200 OK\n\rContent-Length: %d\n\rContent-Type: text\n\rConnection: Close\n\r\n\r",strlen(responseHtml));
                                client.send(echoHeader,strlen(echoHeader));
                                client.send(responseHtml,strlen(responseHtml));
                                clientIsConnected = false;
                                ByzanceLogger::debug("echo back done.\n");
                            }
                        }
                        break;
                }
            }
            ByzanceLogger::debug("close connection.\ntcp server is listening...\n");
            client.close();
        }
    }
}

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

void Byzance::mqtt_packet_process(MQTT::MessageData& md) {

	// odchozí topic
	string outcomming_topic_name;
	outcomming_topic_name+="yoda_";
	outcomming_topic_name+=Byzance::_fullID;

	// příchozí data jsou zatím neurčitého typu
	// později zvaliduju, jestli je to JSON objekt
	picojson::value json_data_incomming;

	// odchozí data budou typu JSON objekt
	picojson::object json_object_outcomming;
	json_object_outcomming["type"] = picojson::value("response");

	// z příchozího payloadu si udělám string
	string payload_incomming ((char*) md.message.payload, md.message.payloadlen);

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
				string topic_incomming ((char*) md.topicName.lenstring.data, md.topicName.lenstring.len);

				std::size_t pos;
				string subtopic;

				// command_in
				pos=topic_incomming.find("/command_in/");
				if (pos!=std::string::npos){
					subtopic = topic_incomming.substr(pos + strlen("/command_in/"));

					outcomming_topic_name+="/command_out/";
					outcomming_topic_name+=subtopic;

					YodaG2Commands::process(json_data_incomming, json_object_outcomming, subtopic);
				}

				// settings_in
				pos=topic_incomming.find("/settings_in/");
				if (pos!=std::string::npos){
					subtopic = topic_incomming.substr(pos + strlen("/settings_in/"));

					outcomming_topic_name+="/settings_out/";
					outcomming_topic_name+=subtopic;

					YodaG2Settings::process(json_data_incomming, json_object_outcomming, subtopic);
				}

				// info_in
				pos=topic_incomming.find("/info_in/");
				if (pos!=std::string::npos){
					subtopic = topic_incomming.substr(pos + strlen("/info_in/"));

					outcomming_topic_name+="/info_out/";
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
	string str = picojson::value(json_object_outcomming).serialize();
	#if ENABLE_JSON_CONSOLE
		ByzanceLogger::debug("************************************\n");
		ByzanceLogger::debug("* Outcomming JSON:\n");
		for (picojson::object::const_iterator i = json_object_outcomming.begin(); i != json_object_outcomming.end(); ++i) {
			ByzanceLogger::debug("* %s - %s\n", i->first.c_str(), i->second.to_str().c_str());
		}
		ByzanceLogger::debug("************************************\n");
	#endif

	/*****************************************************
	 *
	 *     ODESLÁNÍ DO BROKERU
	 *
	 *****************************************************/
	Byzance::_client->publish(outcomming_topic_name.c_str(), (char*)str.c_str(), str.length(), MQTT::QOS1);

}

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


		/*
		 * Do device data se uloží
		 * 1. a 2. byte = délka topicu
		 * 3. a 4. byte = délka payloadu
		 * ostatní byty = za sebou topic name, ukoncovaci znak a pak payload
		 */
		/*uint8_t device_data[MQTT_MAX_PACKET_SIZE];
		uint32_t device_data_length = 4 + incomming_topic_name.length() + incomming_payload.length() + 1;	// +1 za vlozeny '\0' mezi topicName a payload

		// Pripravim si delky jednotlivych casti.
		device_data[0] = (uint8_t) ((incomming_topic_name.length() >> 8) & 0xFF);   // MSB
		device_data[1] = (uint8_t) ((incomming_topic_name.length() >> 0) & 0xFF);   // LSB
		device_data[2] = (uint8_t) ((incomming_payload.length() >> 8) & 0xFF);   // MSB
		device_data[3] = (uint8_t) ((incomming_payload.length() >> 0) & 0xFF);   // LSB


		// Prekopiruju topicName a payload do spolecne promenne.
		memcpy(device_data + 4, incomming_topic_name.c_str(), incomming_topic_name.length());
		device_data[4 + incomming_topic_name.length()] = '\0';	// Pridam si ukoncovaci znak.
		memcpy(device_data + 4 + incomming_topic_name.length() + 1, incomming_payload.c_str(), incomming_payload.length());	// +1 za vlozeny '\0' mezi topicName a payload
	*/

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
	usShortId = _dev_list->get_short_id(fullID);
	Byzance::_pBus->SendData(msg, len, usShortId);
}


/**
 * Do tohoto callbacku skoci program, pokud prisla zprava z Device do Yody a je treba ji serializovat do MQTT syntaxe a poslat brokerovi
 *
 * @param fullID 	FullID device, od ktereho zprava prisla.
 * @param data 		Data prijmuta od device, obsahuji zakodovanou MQTT zprravu.
 */
void Byzance::device_incomming_message(char* fullID, uint8_t* data){
    char response_topic_name[MQTT_MAX_TOPIC_SIZE], pretopic_name[MQTT_MAX_TOPIC_SIZE];
    uint16_t response_topic_len;
	char response_payload[MQTT_MAX_PAYLOAD_SIZE];
	uint16_t us_payload_len;

	ByzanceLogger::log("DEVICE CALLBACK (OUT)\n");

	// Pretvorim zpravu z protokolu do MQTT podoby a pripojim pocatecni cast MQTT topicu
	sprintf(pretopic_name, "yoda_%s/device_out/%s/", Byzance::_fullID, fullID); 		// Prvni cast topicu

	convert_protocol_to_mqtt(response_topic_name, &response_topic_len, response_payload, &us_payload_len, data, pretopic_name);

	ByzanceLogger::debug("pretopic_name=%s, response_topic_name=%s, us_payload_len=%dB\n", pretopic_name, response_topic_name, us_payload_len);

	// Poslu MQTT ven z Yody
	Byzance::_client->publish(response_topic_name, response_payload, us_payload_len, MQTT::QOS1);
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

#endif
