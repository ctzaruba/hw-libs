#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)

#include "ByzanceLogger.h"
#include "ByzanceCore.h"
#include "Byzance_YODAG2.h"
#include "ByzanceMacros.h"

#include "extmem_config.h"
#include "intmem_config.h"

//#include "DevList.h"

#include "ProtocolDefinitions.h"
#include "SerialProtocol.h"
#include "Protocol.h"
#include "CommunicationInterface.h"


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

extern DigitalOut		ledRed;
extern DigitalOut		ledGreen;

#if ENABLE_LED_SYS
extern DigitalOut		ledSys;
#endif


Byzance_Err_TypeDef Byzance::connect() {
	int rc;

	// TODO potom vyhodit,
	// slouzi k vyrobe frekvence pro ethernetovy budic
    HAL_RCC_MCOConfig(RCC_MCO1, RCC_MCO1SOURCE_HSE, RCC_MCODIV_1);

	Byzance::_ledSys = new PwmOut(LED_SYS);

	if (ByzanceCore::_analogInputs == NULL) {
		ByzanceCore::_analogInputs = new vector<ByzanceAnalogInputRegistration>;
	}
	if (ByzanceCore::_digitalInputs == NULL) {
		ByzanceCore::_digitalInputs = new vector<ByzanceDigitalInputRegistration>;
	}
	if (ByzanceCore::_messageInputs == NULL) {
		ByzanceCore::_messageInputs = new vector<ByzanceMessageInputRegistration>;
	}

	Byzance::_sysLedSpeed = 5;

	Byzance::_ledSysThread = new Thread(&Byzance::led_sys_thread, NULL, osPriorityLow, 1024);

    //ByzanceLogger::debug("Byzance init\n");
    ByzanceLogger::debug("Byzance init (%s)\n", __TIME__);

	// TODO: only fix for crystal on YodaG2
	HAL_RCC_MCOConfig(RCC_MCO1, RCC_MCO1SOURCE_HSE, RCC_MCODIV_1);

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

	rc = Byzance::_extmem->init(&spi_settings);
	if(rc) {
		ByzanceLogger::debug("**** Extmem init FAIL *****\n");
	} else {
		ByzanceLogger::debug("**** Extmem init OK *****\n");
	}

	// Protocol:
	Byzance::_pBus = new SerialProtocol(Y05, Y04, 115200, Y03, &sMyShortId);	// Y3 = dir yoda + exp. board
	Byzance::_dev_list = new DevList(Byzance::_extmem);
	Byzance::_pBus->AttachDevList(_dev_list);
	Byzance::_pBus->AttachExtMem(&Byzance::_extmem);
	Byzance::_pBus->AttachRxFinished(&BusRs485_CallbackRxFinished);
	Byzance::_pBus->AttachTxFinished(&BusRs485_CallbackTxFinished);
	Byzance::_pBus->AttachRxLongData(&BusRs485_CallbackRxLongData);
	Byzance::_pBus->AttachRxLongPart(&BusRs485_CallbackRxLongPart);
	Byzance::_pBus->AttachOverFlow(&BusRs485_CallbackOverFlow);
	Byzance::_pBus->AttachTxFailed(&BusRs485_CallbackTxFailed);

	Byzance::_communicationThread = new Thread(&Byzance::CommunicationStateMachine, NULL, osPriorityHigh, 4096);


#if ENABLE_ETH_CONNECTION

	// this is blocking and takes few seconds to pass
	// TODO: dodělat této třídě zvlášť connect, který bude mít návratovou hodnotu, aby bylo možné zjistit, jestli se připojila
	// bez ní se to zkouší připojit, i když je linková vrstva odpojená a je to tomu úplně u prdele
    Byzance::_ipstack = new MQTTEthernet();


    rc = Byzance::_ipstack->Connect(5000);
    ByzanceLogger::debug("_ipstack connect rc=%d\n", rc);

    /*
    while(Byzance::_ipstack->getEth().isLinked()==0){
    	ByzanceLogger::debug("Link is down\n");
    }
    */
    //ByzanceLogger::debug("Jedna\n");

    Byzance::_macAddress = Byzance::_ipstack->getEth().getMACAddress();

    //ByzanceLogger::debug("Dva\n");

    static char full_id[32];
    get_full_id(full_id);
    Byzance::_fullID = full_id;

    /*
     * mqtt broker IP + port
     */
    char hostname[32];
    int port;

    char mqttIP[4];
    uint32_t mqttPort;

    _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_IP, mqttIP, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_IP);
    _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PORT, &mqttPort, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PORT);

    //if((mqttIP[0]=0x00) && (mqttIP[1]=0x00) && (mqttIP[2]=0x00) && (mqttIP[3]=0x00)) return BYZANCE_IP_ERROR;
    //if((mqttIP[0]=0xFF) && (mqttIP[1]=0xFF) && (mqttIP[2]=0xFF) && (mqttIP[3]=0xFF)) return BYZANCE_IP_ERROR;

    //if((mqttPort == 0x00000000) || (mqttPort == 0xFFFFFFFF)) return BYZANCE_IP_ERROR;

    sprintf(hostname, "%d.%d.%d.%d", mqttIP[0], mqttIP[1], mqttIP[2], mqttIP[3]);

    port = mqttPort;

	/*
	 * mqtt broker user+pass
	 */

    char mqtt_username[64];
    char mqtt_password[64];

    _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_USERNAME, mqtt_username, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_USERNAME);
    _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PASSWORD, mqtt_password, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PASSWORD);

    if((mqtt_username[0] == 0x00)||(mqtt_username[0] == 0xFF)) return BYZANCE_MQTT_CREDENTIAL_ERROR;
    if((mqtt_password[0] == 0x00)||(mqtt_password[0] == 0xFF)) return BYZANCE_MQTT_CREDENTIAL_ERROR;

    ByzanceLogger::debug("YODA IP Address\t= %s\n", Byzance::_ipstack->getEth().getIPAddress());
    ByzanceLogger::debug("YODA MAC Address\t= %s\n", Byzance::_macAddress);
    ByzanceLogger::debug("YODA 24B FULL ID\t= %s\n", Byzance::_fullID);
    ByzanceLogger::debug("BROKER IP:PORT\t= %s:%d\n", hostname, port);
    ByzanceLogger::debug("BROKER username\t= %s\n", mqtt_username);
    ByzanceLogger::debug("BROKER password\t= %s\n", mqtt_password);

    Byzance::_client = new MQTT::Client<MQTTEthernet, Countdown, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>(*Byzance::_ipstack, 15000);
    
    //192.168.65.237:1881 // Tom
    //192.168.65.30:1881 // David
	//192.168.65.179:1881 // Martin

    // Socket connect
    //ByzanceLogger::debug("Connecting to %s:%d\n", hostname, port);
    rc = Byzance::_ipstack->connect(const_cast<char*>(hostname), port);
    if (rc == -2){
    	ByzanceLogger::debug("new:: Link is DOWN\n", rc);
    	return BYZANCE_LINKED_DOWN;
    } else if(rc==-1){
        ByzanceLogger::debug("rc from TCP connect is %d\n", rc);
    	return BYZANCE_IP_ERROR;
    }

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
        return BYZANCE_MQTT_CONNECTION_ERROR;
    }
    
    ByzanceLogger::debug("MQTT connected\n");

    // Subscribe to digital in
    static char digitalInTopic[MQTT_MAX_TOPIC_SIZE];
    snprintf(digitalInTopic, sizeof(digitalInTopic), "yoda_%s/digital_in/+", Byzance::_fullID);
    ByzanceLogger::debug("Going subscribe topic %s\n", digitalInTopic);
    if ((rc = Byzance::_client->subscribe(digitalInTopic, MQTT::QOS1, &Byzance::mqtt_digital_inputs_message_arrived)) != 0){
        ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
        return BYZANCE_MQTT_SUBSCRIBE_ERROR;
    }

    // Subscribe to analog in
    static char analogInTopic[MQTT_MAX_TOPIC_SIZE];
    snprintf(analogInTopic, sizeof(analogInTopic), "yoda_%s/analog_in/+", Byzance::_fullID);
    ByzanceLogger::debug("Going subscribe topic %s\n", analogInTopic);
    if ((rc = Byzance::_client->subscribe(analogInTopic, MQTT::QOS1, &Byzance::mqtt_analog_inputs_message_arrived)) != 0){
        ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
        return BYZANCE_MQTT_SUBSCRIBE_ERROR;
    }

    // Subscribe to message in
    static char messageInTopic[MQTT_MAX_TOPIC_SIZE];
    snprintf(messageInTopic, sizeof(messageInTopic), "yoda_%s/message_in/+", Byzance::_fullID);
    ByzanceLogger::debug("Going subscribe topic %s\n", messageInTopic);
    if ((rc = Byzance::_client->subscribe(messageInTopic, MQTT::QOS1, &Byzance::mqtt_message_inputs_message_arrived)) != 0){
        ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
        return BYZANCE_MQTT_SUBSCRIBE_ERROR;
    }

    /*
     * Používají se topicy command_in a command_out.
     * Pokud do nějakého topicu něco pošlu a jsem do něho subscribovaný, tak mi to dojde zpátky.
     * To úplně nechci, proto se subscribuju jenom do topicu command_in (z pohledu yody)
     * a topic command_out nesubscribuju a v příslušném místě tam jenom nasypu odpověď.
     */

    // Subscribe to command in
    static char commandsTopic[MQTT_MAX_TOPIC_SIZE];
    snprintf(commandsTopic, sizeof(commandsTopic), "yoda_%s/command_in/#", Byzance::_fullID);
    ByzanceLogger::debug("Going subscribe topic %s\n", commandsTopic);
    if ((rc = Byzance::_client->subscribe(commandsTopic, MQTT::QOS1, &Byzance::mqtt_commands_arrived)) != 0){
        ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
        return BYZANCE_MQTT_SUBSCRIBE_ERROR;
    }

    /*
     * Konfigurace YODY je odebíraná topicem config_in
     */
    static char configTopic[MQTT_MAX_TOPIC_SIZE];
    snprintf(configTopic, sizeof(configTopic), "yoda_%s/config_in/#", Byzance::_fullID);
    ByzanceLogger::debug("Going subscribe topic %s\n", commandsTopic);
    if ((rc = Byzance::_client->subscribe(configTopic, MQTT::QOS1, &Byzance::mqtt_config_arrived)) != 0){
        ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
        return BYZANCE_MQTT_SUBSCRIBE_ERROR;
    }

    /*
     * DEBUG topic config_in
     */
    static char debugTopic[MQTT_MAX_TOPIC_SIZE];
    snprintf(debugTopic, sizeof(debugTopic), "yoda_%s/debug_in/#", Byzance::_fullID);
    ByzanceLogger::debug("Going subscribe topic %s\n", debugTopic);
    if ((rc = Byzance::_client->subscribe(debugTopic, MQTT::QOS1, &Byzance::mqtt_debug_arrived)) != 0){
        ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
        return BYZANCE_MQTT_SUBSCRIBE_ERROR;
    }

    /*
     * DEVICE topic
     */
    static char deviceTopic[MQTT_MAX_TOPIC_SIZE];
    snprintf(deviceTopic, sizeof(deviceTopic), "yoda_%s/device_in/#", Byzance::_fullID);
    ByzanceLogger::debug("Going subscribe topic %s\n", deviceTopic);
    if ((rc = Byzance::_client->subscribe(deviceTopic, MQTT::QOS1, &Byzance::mqtt_device_topic)) != 0){
        ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
        return BYZANCE_MQTT_SUBSCRIBE_ERROR;
    }

    Byzance::mqtt_send_init_state();

    // Start thread
    Byzance::_mqttThread = new Thread(&Byzance::mqtt_thread, NULL, osPriorityLow, 4096);
    Byzance::_httpThread = new Thread(&Byzance::http_thread, NULL, osPriorityLow, 4096);
#endif
    _sysLedSpeed = 1;

    return BYZANCE_OK;
}

void Byzance::mqtt_send_state() {
    char topicName[MQTT_MAX_TOPIC_SIZE];
    snprintf(topicName, sizeof(topicName), "yoda_%s/command_out/state", Byzance::_fullID);
    char payload[256];
    snprintf(payload, sizeof(payload), "BUILD_ID=%s\n", TOSTRING(__BUILD_ID__));
    ByzanceLogger::debug("Send message with payload=%s to topic=%s\n", payload, topicName);
    Byzance::_client->publish(topicName, payload, strlen(payload), MQTT::QOS1);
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
void Byzance::mqtt_thread(void const *args) {
    BYZANCE_UNUSED_ARG(args);
    while(true) {

		#if ENABLE_COMMUNICATION_THREAD_MESSAGES
        ByzanceLogger::debug("_ipstack->isConnected=%d\n", Byzance::_ipstack->isConnected());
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

        //ByzanceLogger::debug("Link= %d\n", Byzance::_ipstack->getEth().isLinked());
    }
}

void Byzance::led_sys_thread(void const *args) {
  //  BYZANCE_UNUSED_ARG(args);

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
void Byzance::CommunicationStateMachine(void const *args){
	while(true){
		Byzance::_pBus->StateMachine();
		//ByzanceLogger::debug("State machine ready x.\n");
		Thread::wait(10);
	}
}

void Byzance::http_thread(void const *args) {
    BYZANCE_UNUSED_ARG(args);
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

void Byzance::mqtt_commands_arrived(MQTT::MessageData& md) {

	/*
	 * Následujících 5 skupin proměnných by mohly být spojené do jedné skupiny
	 *
	 * Tento přístup ale přináší možnost toho, že packety s firmwarem
	 * můžou chodit různě namíchané pro různé zařízení a aplikace proti tomu bude odolná
	 * a packety správně interpretuje
	 */

	static uint32_t yoda_firmware_crc_calculated;
	static uint32_t yoda_firmware_crc_counter;
	static uint32_t yoda_firmware_size;

	static uint32_t yoda_backup_crc_calculated;
	static uint32_t yoda_backup_crc_counter;
	static uint32_t yoda_backup_size;

	static uint32_t yoda_bootloader_crc_calculated;
	static uint32_t yoda_bootloader_crc_counter;
	static uint32_t yoda_bootloader_size;

	static uint32_t device_firmware_crc_calculated;
	static uint32_t device_firmware_crc_counter;
	static uint32_t device_firmware_size;

	static uint32_t device_bootloader_crc_calculated;
	static uint32_t device_bootloader_crc_counter;
	static uint32_t device_bootloader_size;

	MQTT::Message &message = md.message;
	string topicName((char*) md.topicName.lenstring.data, md.topicName.lenstring.len);
	//ByzanceLogger::debug("Incoming topic:%s\n", topicName.c_str());

    char response_topic_name[MQTT_MAX_TOPIC_SIZE];
	char response_payload[MQTT_MAX_PAYLOAD_SIZE];
	sprintf(response_payload, "ok"); // payload odpovědi je zatím defaultně OK

	char subtopic2[MQTT_MAX_TOPIC_SIZE];
	char subtopic3[MQTT_MAX_TOPIC_SIZE];

	int i = 0;
	int res = 0;

    uint32_t flag = 0;

	// načte druhý a třetí level topicu do proměnné
	res = get_subtopic(topicName, subtopic2, 2);
	res = get_subtopic(topicName, subtopic3, 3);

	//ByzanceLogger::debug("sub2 = %s\n", subtopic2);
	//ByzanceLogger::debug("sub3 = %s\n", subtopic3);

	//string command = topicName.substr(topicName.rfind("/") + 1);

    //ByzanceLogger::debug("command=%s ", command.c_str());
    //ByzanceLogger::debug("data=%.*s\n", message.payloadlen, (char*)message.payload);

    if (strcmp("state", subtopic2) == 0) {

        Byzance::mqtt_send_state();

    } else if (strcmp("restart", subtopic2) == 0){

    	ByzanceLogger::debug("Restarting\n");
    	wait_ms(200);
    	HAL_NVIC_SystemReset();

    } else if (strcmp("device", subtopic2) == 0){

    	string received_payload((char*) message.payload, message.payloadlen);

    	// prida novy device
    	if (strcmp("set", subtopic3) == 0){

    		// todo: vyřešit varianty,
    		//- kdy se zařízení přidá v pořádku (nikdy v listu nebylo)
    		//- když už zařízení s tímto ID existuje
    		//- kdy nastala chyba (list je plny etc.)

			ByzanceLogger::debug("Adding new device %s\n", received_payload.c_str());

			int16_t short_id = 0;
			short_id = Byzance::_dev_list->add_device((char*)received_payload.c_str(), 1);
			// error
			if(short_id<0){
				sprintf(response_payload, "error");
				ByzanceLogger::debug("Adding of device %s failed\n", received_payload.c_str());
			} else {
				sprintf(response_payload, "ok");
				ByzanceLogger::debug("Adding of device %s sucessed, short id = %d\n", received_payload.c_str(), short_id);
			}

    		// potvrdí pridani
    		snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device/%s", Byzance::_fullID, subtopic3);
    		Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

    	// odebere device
    	} if (strcmp("remove", subtopic3) == 0){

    		// todo: vyřešit varianty,
    		//- kdy se zařízení odebere v pořádku (bylo v listu a odebralo se)
    		//- když zařízení nebylo odebráno (nikdy v listu nebylo)
    		//- kdy nastala chyba (list je prazdny etc.)

    		//string received_full_id((char*) message.payload, message.payloadlen);
			ByzanceLogger::debug("Removing device %s\n", received_payload.c_str());

			int16_t res = 0;
			res = Byzance::_dev_list->remove_device((char*)received_payload.c_str());
			// error
			if(res<=0){
				sprintf(response_payload, "error");
				ByzanceLogger::debug("Removing device %s failed\n", received_payload.c_str());
			} else {
				sprintf(response_payload, "ok");
				ByzanceLogger::debug("Removing device %s sucessed\n", received_payload.c_str());
			}

      		snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device/%s", Byzance::_fullID, subtopic3);
        	Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

        // zjisti aktualni stav
    	} if (strcmp("check", subtopic3) == 0){

    		// todo: vyřešit varianty,
    		//- kdyz zarizeni neni v listu a zeptam se na jeho stav

			ByzanceLogger::debug("Checking device %s\n", received_payload.c_str());

			int16_t res = 0;
			res = Byzance::_dev_list->get_short_id((char*)received_payload.c_str());
			// error
			if(res<=0){
				sprintf(response_payload, "error");
				ByzanceLogger::debug("Device %s doesn't exist in yoda\n", received_payload.c_str());
			} else {
				sprintf(response_payload, "ok");
				ByzanceLogger::debug("Device %s does exist in yoda\n", received_payload.c_str());
			}

    		snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device/%s", Byzance::_fullID, subtopic3);
    		Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

    	// zjisti adresu zarizeni na konkretni pozici
    	} if (strcmp("get", subtopic3) == 0){

    		// todo: poresit, kdyz pozadam o pozici vyssi, nez je pozic v devlistu

    		uint32_t pos = 0;
    		pos = atoi(received_payload.c_str());
			ByzanceLogger::debug("Getting device at position %d\n", pos);

			char *full_id;

			full_id = Byzance::_dev_list->get_full_id_at_index(pos);
			// error
			if(full_id==NULL){
				sprintf(response_payload, "error");
				ByzanceLogger::debug("Device %s doesn't exist in yoda\n", received_payload.c_str());
			} else {
				sprintf(response_payload, full_id);
				ByzanceLogger::debug("Device[%d] = %s\n", pos, full_id);
			}

    		snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device/%s", Byzance::_fullID, subtopic3);
    		Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

    	// zjisti pocet zarizeni, se kteryma se ma bavit
    	} if (strcmp("get_devcounter", subtopic3) == 0){

			ByzanceLogger::debug("Getting devcounter\n");

			uint32_t len = 0;
			len = Byzance::_dev_list->list_length();
			sprintf(response_payload, "%d", len);
			ByzanceLogger::debug("len = %d\n", len);

    		snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device/%s", Byzance::_fullID, subtopic3);
    		Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

    	}

    } else if(strcmp("upload_start", subtopic3) == 0){

		uint32_t subsector_begin = 0;
		uint32_t subsector_counter = 0;

		if(strcmp("yoda_firmware", subtopic2) == 0){

			string yoda_firmware_size_string((char*) message.payload, message.payloadlen);
			yoda_firmware_size = atoi(yoda_firmware_size_string.c_str());
			ByzanceLogger::debug("Receiving %d bytes of yoda_firmware\n", yoda_firmware_size);

			yoda_firmware_crc_counter		= 0;
			yoda_firmware_crc_calculated	= 0;

			// TODO: podle velikosti prijate binarky overi, jestli je v ext pameti a v MCU dost mista
			// pokud ne, vyhodi zrovna chybu a prerusi proces update

			// zapíše flashFlag = 0;
			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_FLASHFLAG, (char*)&flag, EXTMEM_SIZEOF_FLASHFLAG);

			// zapíše size
			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_FIRMWARE_SIZE, (char*)&yoda_firmware_size, EXTMEM_SIZEOF_YODA_FIRMWARE_SIZE);

			// promaže paměť
			subsector_begin		= Byzance::_extmem->calculate_subsector_index(EXTPART_YODA_FIRMWARE);
			subsector_counter	= Byzance::_extmem->calculate_subsector_index(EXTPART_YODA_FIRMWARE+yoda_firmware_size) - Byzance::_extmem->calculate_subsector_index(EXTPART_YODA_FIRMWARE) + 1;
			ByzanceLogger::debug("mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsector_counter, subsector_begin);
			Byzance::_extmem->erase_subsectors(subsector_begin, subsector_counter);
			ByzanceLogger::debug("smazano= %d\n", yoda_firmware_size);

			// potvrdí start update
			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/yoda_firmware/upload_start", Byzance::_fullID);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("device_firmware", subtopic2) == 0){

			string device_firmware_size_string((char*) message.payload, message.payloadlen);
			device_firmware_size = atoi(device_firmware_size_string.c_str());
			ByzanceLogger::debug("Receiving %d bytes of device_firmware\n", device_firmware_size);

			// TODO: podle velikosti prijate binarky overi, jestli je v externi pameti a v MCU dost mista
			// pokud ne, vyhodi zrovna chybu a prerusi proces update

			// nezapisuju flash flag

			// zapíše size
			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVICE_FIRMWARE_SIZE, (char*)&device_firmware_size, EXTMEM_SIZEOF_DEVICE_FIRMWARE_SIZE);

			// promaže paměť
			subsector_begin		= Byzance::_extmem->calculate_subsector_index(EXTPART_DEVICE_FIRMWARE);
			subsector_counter	= Byzance::_extmem->calculate_subsector_index(EXTPART_DEVICE_FIRMWARE+device_firmware_size) - Byzance::_extmem->calculate_subsector_index(EXTPART_DEVICE_FIRMWARE) + 1;
			ByzanceLogger::debug("mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsector_counter, subsector_begin);
			Byzance::_extmem->erase_subsectors(subsector_begin, subsector_counter);
			ByzanceLogger::debug("smazano= %d\n", device_firmware_size);

			// potvrdí start update
			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device_firmware/upload_start", Byzance::_fullID);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("yoda_backup", subtopic2) == 0){

			string yoda_backup_size_string((char*) message.payload, message.payloadlen);
			yoda_backup_size = atoi(yoda_backup_size_string.c_str());
			ByzanceLogger::debug("Receiving %d bytes of yoda_backup\n", yoda_backup_size);

			// TODO: podle velikosti prijate binarky overi, jestli je v externi pameti a v MCU dost mista
			// pokud ne, vyhodi zrovna chybu a prerusi proces update

			// nezapisuju flash flag

			// zapíše size
			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BACKUP_SIZE, (char*)&yoda_backup_size, EXTMEM_SIZEOF_YODA_BACKUP_SIZE);

			// promaže paměť
			subsector_begin		= Byzance::_extmem->calculate_subsector_index(EXTPART_BACKUP_FIRMWARE);
			subsector_counter	= Byzance::_extmem->calculate_subsector_index(EXTPART_BACKUP_FIRMWARE+yoda_backup_size) - Byzance::_extmem->calculate_subsector_index(EXTPART_BACKUP_FIRMWARE) + 1;
			ByzanceLogger::debug("mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsector_counter, subsector_begin);
			Byzance::_extmem->erase_subsectors(subsector_begin, subsector_counter);
			ByzanceLogger::debug("smazano= %d\n", yoda_backup_size);

			// potvrdí start update
			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/yoda_backup/upload_start", Byzance::_fullID);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("yoda_bootloader", subtopic2) == 0){

			string yoda_bootloader_size_string((char*) message.payload, message.payloadlen);
			yoda_bootloader_size = atoi(yoda_bootloader_size_string.c_str());
			ByzanceLogger::debug("Receiving %d bytes of yoda_bootloader\n", yoda_backup_size);

			// TODO: podle velikosti prijate binarky overi, jestli je v externi pameti a v MCU dost mista
			// pokud ne, vyhodi zrovna chybu a prerusi proces update

			// promaže externí paměť
			subsector_begin		= Byzance::_extmem->calculate_subsector_index(EXTPART_BOOTLOADER);
			subsector_counter	= Byzance::_extmem->calculate_subsector_index(EXTPART_BOOTLOADER+yoda_bootloader_size) - Byzance::_extmem->calculate_subsector_index(EXTPART_BOOTLOADER) + 1;
			ByzanceLogger::debug("mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsector_counter, subsector_begin);
			Byzance::_extmem->erase_subsectors(subsector_begin, subsector_counter);
			ByzanceLogger::debug("smazano= %d\n", yoda_bootloader_size);

			// potvrdí start update
			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/yoda_bootloader/upload_start", Byzance::_fullID);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		}  else if (strcmp("device_bootloader", subtopic2) == 0){

			string device_bootloader_size_string((char*) message.payload, message.payloadlen);
			device_bootloader_size = atoi(device_bootloader_size_string.c_str());
			ByzanceLogger::debug("Receiving %d bytes of device_bootloader\n", device_bootloader_size);

			// TODO: podle velikosti prijate binarky overi, jestli je v externi pameti a v MCU dost mista
			// pokud ne, vyhodi zrovna chybu a prerusi proces update

			// potvrdí start update
			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device_bootloader/upload_start", Byzance::_fullID);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		}

	} else if (strcmp("upload_end", subtopic3) == 0) {

		if (strcmp("yoda_firmware", subtopic2) == 0){

			ByzanceLogger::debug("yoda_firmware END\n");

			ByzanceLogger::debug("Calculated yoda_firmware CRC is 0x%08X\n", yoda_firmware_crc_calculated);
			yoda_firmware_crc_counter = 0;
			yoda_firmware_size = 0;

			// TODO: tady by se měla vypočítaná hodnota CRC porovnat s přijatou
			// pokud se nebude shodovat, vyhodí chybu Homerovi a nezapne flag
			// pokud se bude shodovat, potvrdí to homerovi, zapne flag a zapise do EXTMEM_CONFIG CRC
			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_FIRMWARE_CRC, (char*)&yoda_firmware_crc_calculated, EXTMEM_SIZEOF_YODA_FIRMWARE_CRC);

			// přepne flashFlag na 1
			flag = 1;
			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_FLASHFLAG, (char*)&flag, EXTMEM_SIZEOF_FLASHFLAG, true);

			// potvrdí end update
			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/yoda_firmware/upload_end", Byzance::_fullID);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("device_firmware", subtopic2) == 0){

			ByzanceLogger::debug("device_firmware END\n");

			ByzanceLogger::debug("Calculated device_firmware CRC is 0x%08X\n", device_firmware_crc_calculated);
			device_firmware_crc_counter = 0;
			device_firmware_size = 0;

			// TODO: tady by se měla vypočítaná hodnota CRC porovnat s přijatou
			// pokud se nebude shodovat, vyhodí chybu Homerovi
			// pokud se bude shodovat, potvrdí to homerovi a zapise do EXTMEM_CONFIG CRC
			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVICE_FIRMWARE_CRC, (char*)&device_firmware_crc_calculated, EXTMEM_SIZEOF_DEVICE_FIRMWARE_CRC);

			// potvrdí end update
			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device_firmware/upload_end", Byzance::_fullID);
			sprintf(response_payload, "ok");
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("yoda_backup", subtopic2) == 0){

			ByzanceLogger::debug("yoda_backup END\n");

			ByzanceLogger::debug("Calculated yoda_backup CRC is 0x%08X\n", yoda_backup_crc_calculated);
			yoda_backup_crc_counter = 0;
			yoda_backup_size = 0;

			// TODO: tady by se měla vypočítaná hodnota CRC porovnat s přijatou
			// pokud se nebude shodovat, vyhodí chybu Homerovi
			// pokud se bude shodovat, potvrdí to homerovi a zapise do EXTMEM_CONFIG CRC
			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BACKUP_CRC, (char*)&yoda_backup_crc_calculated, EXTMEM_SIZEOF_YODA_BACKUP_CRC);

			// potvrdí end update
			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/yoda_backup/upload_end", Byzance::_fullID);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("yoda_bootloader", subtopic2) == 0){

			ByzanceLogger::debug("yoda_bootloader END\n");

			ByzanceLogger::debug("Calculated yoda_bootloader CRC is 0x%08X\n", yoda_bootloader_crc_calculated);
			yoda_bootloader_crc_counter = 0;
			yoda_bootloader_size = 0;

			// yoda_bootloader CRC se zatim nikam neuklada

			ByzanceLogger::debug("MCU memory erasing...\n");

			// tady se promaže interní paměť
			// tady se z externí paměti zkopíruje binárka do interní

			// potvrdí end update
			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/yoda_bootloader/upload_end", Byzance::_fullID);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("device_bootloader", subtopic2) == 0){

			ByzanceLogger::debug("device_bootloader END\n");

			ByzanceLogger::debug("Calculated device_bootloader CRC is 0x%08X\n", device_bootloader_crc_calculated);
			device_bootloader_crc_counter = 0;
			device_bootloader_size = 0;

			// TODO: tady by se měla vypočítaná hodnota CRC porovnat s přijatou
			// pokud se nebude shodovat, vyhodí chybu Homerovi
			// pokud se bude shodovat, potvrdí to homerovi a zapise do EXTMEM_CONFIG CRC
			Byzance::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BACKUP_CRC, (char*)&yoda_backup_crc_calculated, EXTMEM_SIZEOF_YODA_BACKUP_CRC);

			// potvrdí end update
			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device_bootloader/upload_end", Byzance::_fullID);
			Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);
		}

	} else {

		uint32_t part = 0;
		part = atoi(subtopic3);

		if (strcmp("yoda_firmware", subtopic2) == 0){

			ByzanceLogger::debug("yoda_firmware part=%d\n", part);

			// v teto chvíli by měla být externí paměť promazaná z upload_start
			// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat
			Byzance::_extmem->write_data(EXTPART_YODA_FIRMWARE, (part*256), (char*)message.payload, message.payloadlen, false);

			// prepocita celkove CRC
			for(i=0; ((i<256)&&(yoda_firmware_crc_counter<yoda_firmware_size)); i++){
				yoda_firmware_crc_calculated+=((char*)message.payload)[i];;
				yoda_firmware_crc_counter++;
			}

			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/yoda_firmware/%d", Byzance::_fullID, (int)part);
			//Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("device_firmware", subtopic2) == 0){

			ByzanceLogger::debug("device_firmware part=%d\n", part);

			// v teto chvíli by měla být externí paměť promazaná z upload_start
			// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat
			Byzance::_extmem->write_data(EXTPART_DEVICE_FIRMWARE, (part*256), (char*)message.payload, message.payloadlen, false);

			// prepocita celkove CRC
			for(i=0; ((i<256)&&(device_firmware_crc_counter<device_firmware_size)); i++){
				device_firmware_crc_calculated+=((char*)message.payload)[i];;
				device_firmware_crc_counter++;
			}

			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device_firmware/%d", Byzance::_fullID, (int)part);
			//Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("yoda_backup", subtopic2) == 0){

			ByzanceLogger::debug("yoda_backup part=%d\n", part);

			// v teto chvíli by měla být externí paměť promazaná z upload_start
			// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat
			Byzance::_extmem->write_data(EXTPART_BACKUP_FIRMWARE, (part*256), (char*)message.payload, message.payloadlen, false);

			// prepocita celkove CRC
			for(i=0; ((i<256)&&(yoda_backup_crc_counter<yoda_backup_size)); i++){
				yoda_backup_crc_calculated+=((char*)message.payload)[i];;
				yoda_backup_crc_counter++;
			}

			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/yoda_backup/%d", Byzance::_fullID, (int)part);
			//Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("yoda_bootloader", subtopic2) == 0){

			ByzanceLogger::debug("yoda_bootloader part=%d\n", part);

			// v teto chvíli by měla být externí paměť promazaná z upload_start
			// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat
			// yoda bootloader i device bootloader se zatím ukládají do stejného místa na externí flashce
			Byzance::_extmem->write_data(EXTPART_BOOTLOADER, (part*256), (char*)message.payload, message.payloadlen, false);

			// prepocita celkove CRC
			for(i=0; ((i<256)&&(yoda_bootloader_crc_counter<yoda_bootloader_size)); i++){
				yoda_bootloader_crc_calculated+=((char*)message.payload)[i];;
				yoda_bootloader_crc_counter++;
			}

			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/yoda_bootloader/%d", Byzance::_fullID, (int)part);
			//Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

		} else if (strcmp("device_bootloader", subtopic2) == 0){

			ByzanceLogger::debug("device_bootloader part=%d\n", part);

			// v teto chvíli by měla být externí paměť promazaná z upload_start
			// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat
			// yoda bootloader i device bootloader se zatím ukládají do stejného místa na externí flashce
			Byzance::_extmem->write_data(EXTPART_BOOTLOADER, (part*256), (char*)message.payload, message.payloadlen, false);

			// prepocita celkove CRC
			for(i=0; ((i<256)&&(device_firmware_crc_counter<device_firmware_size)); i++){
				device_firmware_crc_calculated+=((char*)message.payload)[i];;
				device_firmware_crc_counter++;
			}

			snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/command_out/device_bootloader/%d", Byzance::_fullID, (int)part);

		}

        ByzanceLogger::debug("-------------------\n");

		Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);
	}


}

void Byzance::mqtt_config_arrived(MQTT::MessageData& md) {

	MQTT::Message &message = md.message;

	// příchozí data si převedu na stringy
	string incomming_topic_name((char*) md.topicName.lenstring.data, md.topicName.lenstring.len);
	string incomming_payload((char*) message.payload, message.payloadlen);

    char response_topic_name[MQTT_MAX_TOPIC_SIZE];
	char response_payload[MQTT_MAX_PAYLOAD_SIZE];

	// defaultní odchozí payload je příchozí payload
	strncpy(response_payload, incomming_payload.c_str(), incomming_payload.length());
	response_payload[incomming_payload.length()] = '\0'; // terminacni nula, bez ni to samozrejme nefunguje

	char subtopic2[100];
	char subtopic3[100];

	uint32_t tmp32 = 0;
	int res;

	// načte druhý a třetí level topicu do proměnné
	res = get_subtopic(incomming_topic_name, subtopic2, 2);
	res = get_subtopic(incomming_topic_name, subtopic3, 3);

	// TODO: dodělat
	if (strcmp("firmware_autobackup", subtopic2) == 0) {

		if(strcmp("set", subtopic3) == 0){
			// odpoved je automaticky payload prichozi zpravy
			tmp32 = atoi(incomming_payload.c_str());
			_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &tmp32, EXTMEM_SIZEOF_AUTOBACKUP);
		} else if (strcmp("get", subtopic3) == 0){
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &tmp32, EXTMEM_SIZEOF_AUTOBACKUP);
			sprintf(response_payload, "%d", (unsigned int)tmp32);
		}

		// (pro debug - cely nazev topicu pro publish je yoda_be:ff:ff:ff:ff:04/config_in/firmware_autobackup/set)
		sprintf(response_topic_name, "yoda_%s/config_out/firmware_autobackup/%s", Byzance::_fullID, subtopic3);
		Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

	// TODO: dodělat
	} else if (strcmp("datetime", subtopic2) == 0){

		time_t timestamp;

		if(strcmp("set", subtopic3) == 0){

			timestamp = atoi(incomming_payload.c_str());
			ByzanceLogger::debug("Setting timestamp to %d\n", timestamp);

			// todo: do loggeru přepočet na normální datum a čas

			set_time(timestamp);

			sprintf(response_payload, "ok");

		} else if (strcmp("get", subtopic3) == 0){
			time(&timestamp);
			ByzanceLogger::debug("Timestamp is = %d\n", (unsigned int)timestamp);
			sprintf(response_payload, "%d", (unsigned int) timestamp);
		}

		sprintf(response_topic_name, "yoda_%s/config_out/datetime/%s", Byzance::_fullID, subtopic3);
		Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

	// TODO: dodělat
	} else if (strcmp("version", subtopic2) == 0){

		if(strcmp("core", subtopic3) == 0){
			sprintf(response_payload, "%s: %d.%d.%d", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_SUBMINOR);
		} else if (strcmp("library", subtopic3) == 0){
			sprintf(response_payload, "%s: %d.%d.%d", (char*)BYZANCE_LIB_NAME, (unsigned int)BYZANCE_LIB_VERSION_MAJOR, (unsigned int)BYZANCE_LIB_VERSION_MINOR, (unsigned int)BYZANCE_LIB_VERSION_SUBMINOR);
		} else if(strcmp("bootloader", subtopic3) == 0){
			char bootloader_version[4];
			// načte z externí flashky verzi bootloaderu
			_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_VERSION, bootloader_version, EXTMEM_SIZEOF_BOOTLOADER_VERSION);
			sprintf(response_payload, "%c: %d.%d.%d", bootloader_version[0], (unsigned int)bootloader_version[1], (unsigned int)bootloader_version[2], (unsigned int)bootloader_version[3]);
		}

		snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/config_out/version/%s", Byzance::_fullID, subtopic3);
		Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);

	// TODO: dodělat
	} else if (strcmp("firmware_timestamp", subtopic2) == 0){

		snprintf(response_topic_name, sizeof(response_topic_name), "yoda_%s/config_out/firmware_datetime/%s", Byzance::_fullID, subtopic3);
		Byzance::_client->publish(response_topic_name, response_payload, strlen(response_payload), MQTT::QOS1);
	}

	Thread::wait(10);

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

	char device_fullID[32];
	int res;

	MQTT::Message &message = md.message;

	// příchozí topic
	// na druhé úrovni topic name je fullID koncového device
	string incomming_topic_name((char*) md.topicName.lenstring.data, md.topicName.lenstring.len);

	// načte druhý a třetí level topicu do proměnné
	res = get_subtopic(incomming_topic_name, device_fullID, 2);
	if(!res){
		// v teto chvíli je v device_fullID ulozeno device ID
		ByzanceLogger::debug("==device_fullID=%s incomming topic==\n", device_fullID);

		string incomming_payload((char*) message.payload, message.payloadlen);

		/*
		 * Do device data se uloží
		 * 1. byte = délka topicu
		 * 2. byte = délka payloadu
		 * ostatní byty = za sebou topic name a payload
		 */
		uint8_t device_data[MQTT_MAX_PACKET_SIZE];
		uint32_t device_data_length = 2 + incomming_topic_name.length() + incomming_payload.length();

		device_data[0] = incomming_topic_name.length();
		device_data[1] = incomming_payload.length();

		memcpy(device_data+2, incomming_topic_name.c_str(), incomming_topic_name.length());
		memcpy(device_data+2+incomming_topic_name.length(), incomming_payload.c_str(), incomming_payload.length());

		Byzance::device_outcomming_message(device_fullID, device_data, device_data_length);

		/*
		 * V TETO CHVÍLI JE V device_fullID ulozeno plne ID
		 */

	} else {
		// v teto chvíli neni v device_fullID ulozeno nic
		// muze to byt napr. kvuli tomu, ze v topicu vubec nebylo uvedeno
		ByzanceLogger::debug("device_fullID=error");
	}

}

/*
 * Do tohoto callbacku skoci program, pokud je serializovana zprava pro device a ceka na odeslani
 */
void Byzance::device_outcomming_message(char* fullID, uint8_t* msg, uint32_t len){
	int16_t sShortId;

	ByzanceLogger::debug("Full ID=%s, payload_len=%d\n", fullID, len);


	if(fullID == NULL){
		return;
	}
	sShortId = _dev_list->get_short_id(fullID);
	_pBus->SendData((uint8_t *) msg, len, (uint16_t) sShortId);
}

/*
 * Do tohoto callbacku skoci program, pokud prisla zprava z device a je treba ji serializovat do MQTT syntaxe a poslat brokerovi
 */
void Byzance::device_incomming_message(char* fullID, uint8_t* data, uint32_t len){
	ByzanceLogger::debug("1\n");

    char response_topic_name[MQTT_MAX_TOPIC_SIZE];
	char response_payload[MQTT_MAX_PAYLOAD_SIZE];

	ByzanceLogger::debug("2\n");
	// defaultní odchozí payload je OK
	memcpy(response_payload, (const char*) data, (size_t) len);
	ByzanceLogger::debug("3\n");
	response_payload[len] = '\0';


	ByzanceLogger::debug("yoda full id=%s, dev full id=%s\n",  Byzance::_fullID, fullID);

	sprintf(response_topic_name, "yoda_%s/device_out/%s/%s", Byzance::_fullID, fullID, "viktor_topic");
	ByzanceLogger::debug("response_topic_name=%s\n", response_topic_name);
	ByzanceLogger::debug("response_payload=%s\n", response_payload);

	ByzanceLogger::debug("4\n");
	Byzance::_client->publish(response_topic_name, response_payload, len, MQTT::QOS1);

	ByzanceLogger::debug("5\n");
}

#endif
