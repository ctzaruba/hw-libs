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

#include "ByzanceClient.h"

//#define ENABLE_ETH_CONNECTION

Thread                                                                                      *Byzance::_httpThread;
Thread                                                                                      *Byzance::_ledSysThread;
Thread                                                                                      *Byzance::_communicationThread;

char                                                                                        *Byzance::_fullID;

ExtMem	                                                        							*Byzance::_extmem;
PwmOut 																						*Byzance::_ledSys;
uint8_t 																					Byzance::_sysLedSpeed = 5;

ProtocolBus																					*Byzance::_pBus;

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

	ByzanceClient::init(Byzance::_extmem, Byzance::_fullID);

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

	ByzanceClient::run();

    /*
    Byzance::_httpThread = new Thread(osPriorityLow, 4096);
    Byzance::_httpThread->start(&Byzance::http_thread);
    */

    return BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::disconnect() {

    return BYZANCE_OK;
}


/*
void Byzance::attach_new_device(void (*function)(char *)) {
	//Byzance::_pBus->AttachNewDevFound(function);
	ByzanceLogger::debug("[Byzance::attach_new_device] \n", );
}
*/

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

char Byzance::json_validate(message_struct *msg, picojson::value& json){

	// zvaliduju příchozí data, jestli jsou JSON libovolného typu
	string err = picojson::parse(json, msg->payload);
	// validace proběhla bez problémů, je to JSON
	if(err.empty()){

		// příchozí JSON je typu OBJEKT
		if (json.is<picojson::object>()) {

			// zkontroluju, jestli je přítomen povinný label messageId
			if(json.contains("messageId")){
				return JSON_VALIDATOR_OK;

			// incomming json doesn't contain label messageId
			} else {
				return JSON_VALIDATOR_NOT_MSGID;
			}

		// incomming json isn't object
		} else {
			return JSON_VALIDATOR_NOT_OBJECT;
		}

	// incomming json isn't valid
	} else {
		return JSON_VALIDATOR_INVALID;
	}

}

void Byzance::json_show(picojson::value& json){
	ByzanceLogger::debug("*** JSON VALUE *********************\n");
	const picojson::object& o = json.get<picojson::object>();
	for (picojson::object::const_iterator i = o.begin(); i != o.end(); ++i) {
		ByzanceLogger::debug("* %s - %s\n", i->first.c_str(), i->second.to_str().c_str());
	}
	ByzanceLogger::debug("************************************\n");
}

void Byzance::json_show(picojson::object& json){
	ByzanceLogger::debug("*** JSON OBJECT ********************\n");
	for (picojson::object::const_iterator i = json.begin(); i != json.end(); ++i) {
		ByzanceLogger::debug("* %s - %s\n", i->first.c_str(), i->second.to_str().c_str());
	}
	ByzanceLogger::debug("************************************\n");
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

		// příchozí data jsou zatím neurčitého typu
		// později zvaliduju, jestli je to JSON objekt
		picojson::value json_data_incomming;

		// odchozí data budou typu JSON objekt
		picojson::object json_object_outcomming;
		json_object_outcomming["type"] = picojson::value("response");

		// odchozí topic
		string outcomming_topic_name;

		/*****************************************************
		 *
		 *     VALIDACE PŘÍCHOZÍCH DAT
		 *
		 *****************************************************/

		int rc = 0;
		rc = Byzance::json_validate(msg, json_data_incomming);

		if(rc){
			ByzanceLogger::error("INVALID JSON (error=%d)\n", rc);
		} else {
			ByzanceLogger::error("JSON OK\n");

			#if ENABLE_JSON_CONSOLE
			json_show(json_data_incomming);
			#endif

			// příchozí topic vypadá cca takto: yoda_002600513533510B34353732/command_in/upload/start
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

				YodaG2Commands::process(json_data_incomming, json_object_outcomming, subtopic, Byzance::_extmem);
			}

			// settings_in
			pos=topic_incomming.find("settings_in/");
			if (pos!=std::string::npos){
				subtopic = topic_incomming.substr(pos + strlen("settings_in/"));

				outcomming_topic_name+="settings_out/";
				outcomming_topic_name+=subtopic;

				YodaG2Settings::process(json_data_incomming, json_object_outcomming, subtopic, Byzance::_extmem);
			}

			// info_in
			pos=topic_incomming.find("info_in/");
			if (pos!=std::string::npos){
				subtopic = topic_incomming.substr(pos + strlen("info_in/"));

				outcomming_topic_name+="info_out/";
				outcomming_topic_name+=subtopic;

				YodaG2Info::process(json_data_incomming, json_object_outcomming, subtopic, Byzance::_extmem);
			}
		}

		/*****************************************************
		 *
		 *     SERIALIZACE ODPOVĚDI
		 *
		 *****************************************************/


		#if ENABLE_JSON_CONSOLE
		json_show(json_object_outcomming);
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
			ByzanceClient::send(msg_out);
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
void Byzance::device_incomming_message(char* device_fullID, uint8_t* data){
    char 				result_topic_name[MQTT_MAX_TOPIC_SIZE], pretopic_name[MQTT_MAX_TOPIC_SIZE];
	char 				result_payload[MQTT_MAX_PAYLOAD_SIZE];
	uint16_t 			result_topic_len, result_payload_len;
    message_struct 		msg;


	// Pretvorim zpravu z protokolu do MQTT podoby a pripojim pocatecni cast MQTT topicu
	snprintf(pretopic_name, MQTT_MAX_TOPIC_SIZE, "device_out/%s/", device_fullID); 		// Prvni cast topicu
	convert_protocol_to_mqtt(result_topic_name, &result_topic_len, result_payload, &result_payload_len, data, pretopic_name);

	ByzanceLogger::log((const char*)"[Byzance::device_incomming_message] full_id=%s\n\r",device_fullID);
	ByzanceLogger::log((const char*)"[Byzance::device_incomming_message] result_topic_name=%s (%d), result_payload_len=%d\n\r",result_topic_name, result_topic_len, result_payload_len);



	// Predani dat do MQTT bufferu.
	msg.topic.assign(result_topic_name, result_topic_len);
	msg.payload.assign(result_payload, result_payload_len);
	ByzanceClient::send(msg);
}



void Byzance::connected_device(char *fullID) {

	// zareportuje do terminálu
	ByzanceLogger::info(">>>>>>>> New Device %s\n", fullID);

	// vyrobí JSON s povinnýma labelama
	picojson::object json_object_outcomming;
	json_object_outcomming["type"] = picojson::value("report");
	json_object_outcomming["device"] = picojson::value(fullID);
	json_object_outcomming["status"] = picojson::value("connected");

	// serializuje a odešle do brokeru
	string str = picojson::value(json_object_outcomming).serialize();

    message_struct 	msg;
    msg.topic+="report_out/device";
	msg.payload = str;

	ByzanceClient::send(msg);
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
