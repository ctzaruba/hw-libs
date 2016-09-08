#if defined(TARGET_BYZANCE_WRLSKITG2) ||  defined(TARGET_BYZANCE_BUSKITG2)

#include "ByzanceCore.h"
#include "Byzance_DEVICEG2.h"
#include "ByzanceDebug.h"
#include "ByzanceMacros.h"

#include "support_functions.h"

#include "ProtocolDefinitions.h"
#include "ProtocolBus.h"


/*
 * CALLBACK FUNCTIONS
 */
#include "DeviceG2Commands.h"
#include "DeviceG2Settings.h"
#include "DeviceG2Info.h"

/*
 * TODO: tyhle externy jsou prasečina
 * počítá se totiž s tím, že je má uživatel automaticky inicializované
 * což vůbec nemusí mít...
 */
extern DigitalOut		ledRed;
extern DigitalOut		ledGreen;
extern DigitalOut		ledSys;

#define ENABLE_LED_SYS1	1


Thread					*Byzance::_ledSysThread;
Thread					*Byzance::_communicationThread;
PwmOut					*Byzance::_ledSys;
uint8_t					Byzance::_sysLedSpeed = 5;
char                    *Byzance::_fullID;
Sender 					*Byzance::_sender;
IntMem					*Byzance::_int_mem;



	void Byzance::init() {
		/*
		 * Console
		 */
		#if defined(TARGET_BYZANCE_BUSKITG2)
			ByzanceLogger::debug("BUSKITG2 Byzance init.\n");
		#elif defined(TARGET_BYZANCE_WRLSKITG2)
			ByzanceLogger::debug("WRLSKITG2 Byzance init.\n");
		#endif

		/*
		 * SYS LED
		 */
		Byzance::_ledSys = new PwmOut(LED_SYS);
		Byzance::_sysLedSpeed = 5;

		Byzance::_ledSysThread = new Thread(osPriorityLow, 1024);
		Byzance::_ledSysThread->start(&Byzance::led_sys_thread);

		/*
		 * FULL ID
		 */
		static char full_id[32];
		get_full_id(full_id);
		Byzance::_fullID = full_id;
		ByzanceLogger::info("DEVICE 24B FULL ID\t= %s\n", Byzance::_fullID);


		/**
		 * Init interni flash pameti
		 */
		Byzance::_int_mem->init();

		/*
		 * KOMUNIKCNI PROTOCOL
		 */
	    Byzance::_sender = new Sender(NULL);
	    _sender->attach_int_mem(_int_mem);

	    _sender->attach_byzance_callback_rx_finished(callback_rx_finished);
	    _sender->attach_byzance_callback_tx_finished(callback_tx_finished);
	    _sender->attach_byzance_callback_tx_long_data(callback_rx_long_data);
	    _sender->attach_byzance_callback_tx_long_part(callback_rx_long_part);
	    _sender->attach_byzance_callback_overflow(callback_overflow);
	    _sender->attach_byzance_callback_tx_failed(callback_tx_failed);

	    _sender->attach_sender_callback_connection_change(&Byzance::callback_connection_change);
	    _sender->attach_sender_callback_binary_transfered(&Byzance::callback_binary_transfered);


	    Byzance::_communicationThread = new Thread(osPriorityHigh, 4096);
	    Byzance::_communicationThread->start(&Byzance::protocol_thread);
	}

	/*
	 * TODO: přidat dokumentaci :)
	 */
	Byzance_Err_TypeDef Byzance::connect() {

		#if defined(TARGET_BYZANCE_BUSKITG2)
		ByzanceLogger::debug("BUSKITG2 connect start.\n");
		#elif defined(TARGET_BYZANCE_WRLSKITG2)
		ByzanceLogger::debug("WRLSKITG2 connect start.\n");
		#endif



		return BYZANCE_OK;

	}

	/**
	 * State machine cele komunikace.
	 * Vlakno je volano podle volby cekaci doby Thread::wait(50);, po vetsinu casu vlakno spi.
	 * https://developer.mbed.org/questions/4632/Keeping-a-thread-object-alive-without-sp/
	 */
	void Byzance::protocol_thread(){
		Byzance::_sender->run();
	}




	void Byzance::digital_output_set_value(const char *name, bool value) {
		uint8_t device_data[MQTT_MAX_PACKET_SIZE];
		char topic_name[MQTT_MAX_TOPIC_SIZE];
		char payload[10];
		uint16_t device_data_len;


		snprintf(topic_name, MQTT_MAX_TOPIC_SIZE, "/digital_out/%s", name);
		payload[0] = value ? '1' : '0';
		payload[1] = '\0';

		convert_mqtt_to_protocol(device_data, &device_data_len, topic_name, strlen(topic_name), payload, 1);

		ByzanceLogger::debug("[digital_output_set_value] topicName=%s (%dB), payload_len=%dB, device_data_len=%dB\n", topic_name, strlen(topic_name), 1, device_data_len);
		//Byzance::_pBus->send_data(device_data, device_data_len, SHORT_ID_YODA);
	}



	void Byzance::analog_output_set_value(const char *name, float value) {
		uint8_t device_data[MQTT_MAX_PACKET_SIZE];
		char topic_name[MQTT_MAX_TOPIC_SIZE];
		char payload[24];
		uint16_t device_data_len;


		snprintf(topic_name, MQTT_MAX_TOPIC_SIZE, "/digital_out/%s", name);
		snprintf(payload, sizeof(payload), "%f", value);

		convert_mqtt_to_protocol(device_data, &device_data_len, topic_name, strlen(topic_name), payload, strlen(payload));

		ByzanceLogger::debug("[analog_output_set_value] topicName=%s (%dB), payload_len=%dB, device_data_len=%dB\n", topic_name, strlen(topic_name), strlen(payload), device_data_len);
		//Byzance::_pBus->send_data(device_data, device_data_len, SHORT_ID_YODA);
	}

	void Byzance::message_output_set_value(const char *name, ByzanceSerializer* serializer) {
		// not implemented yet
	}

	/**
	 * Do tohoto callbacku skoci program, pokud prisla zprava z Yody do Device a je treba ji zde zpracovat.
	 *
	 * @param
	 * @param
	 */
	//void Byzance::device_incomming_message(char* pcTopicName, uint16_t usTopicLen, char* pcPayload, uint16_t usPayloadLen){
	void Byzance::device_incomming_message(string topic_name, string payload){

		/*
		 * TODO: odstranit bordel na začátku (typu yoda_002600513533510B34353732/device_in/001C00054247430D20363439/)
		 * protože by sem vůbec neměl přijít
		 *
		 *
		 * zatím je to takhle na prasáka
		 */
		char buffer[MQTT_MAX_TOPIC_SIZE];
		char pcPayload[MQTT_MAX_PAYLOAD_SIZE];
		size_t buffer_len = 0;
		buffer_len = (size_t)(topic_name.length() - 65);
		strncpy(buffer, topic_name.data() + 65, buffer_len);
		buffer[buffer_len] = 0x00;

		// odchozí topic
		string outcomming_topic_name;

		// příchozí data jsou zatím neurčitého typu
		// později zvaliduju, jestli je to JSON objekt
		picojson::value json_data_incomming;

		// odchozí data budou typu JSON objekt
		picojson::object json_object_outcomming;
		json_object_outcomming["type"] = picojson::value("response");





		/*****************************************************
		 *
		 *    FIXME FIXME FIXME FIXME FIXME FIXME FIXME FIXME FIXME FIXME FIXME
		 *
		 *****************************************************/
		// z příchozího payloadu si udělám string

		/// co to ma byt?

		char payload_incomming[MQTT_MAX_PAYLOAD_SIZE];
		//string payload_incomming ((char*) pcPayload, usPayloadLen);
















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
					string topic_incomming ((char*) buffer, buffer_len);

					std::size_t pos;
					string subtopic;

					// command_in
					pos=topic_incomming.find("command_in/");
					if (pos!=std::string::npos){
						subtopic = topic_incomming.substr(pos + strlen("command_in/"));

						outcomming_topic_name+="/command_out/";
						outcomming_topic_name+=subtopic;

						DeviceG2Commands::process(json_data_incomming, json_object_outcomming, subtopic);
					}

					// settings_in
					pos=topic_incomming.find("settings_in/");
					if (pos!=std::string::npos){
						subtopic = topic_incomming.substr(pos + strlen("settings_in/"));

						outcomming_topic_name+="/settings_out/";
						outcomming_topic_name+=subtopic;

						DeviceG2Settings::process(json_data_incomming, json_object_outcomming, subtopic);
					}

					// info_in
					pos=topic_incomming.find("info_in/");
					if (pos!=std::string::npos){
						subtopic = topic_incomming.substr(pos + strlen("info_in/"));

						outcomming_topic_name+="/info_out/";
						outcomming_topic_name+=subtopic;

						DeviceG2Info::process(json_data_incomming, json_object_outcomming, subtopic);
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
		 *     ODESLÁNÍ DO YODY
		 *
		 *****************************************************/

		Byzance::device_outcomming_message((char*)outcomming_topic_name.c_str(), outcomming_topic_name.length(), (char*)str.c_str(), str.length());
	}

	/**
	 * Tato fce se musi zavolat, kdyz Device potrebuje poslat MQTT zpravu (pres Yodu) do brokeru
	 *
	 *  @param pcTopicName  	koncova cast nazev topicu, Yoda si dam doplni "yoda_XXXXXXX/device_out/XXXXXXXXXX/
	 *  						pcTopicName muze byt napr. "HlavniTlacitko"
	 *  @pcPayload				payload do MQTT zpravy
	 *  @pcPayloadLen			Velikost payloadu v bytech.
	 */
	void Byzance::device_outcomming_message(char *pcTopicName, uint16_t usTopicLen, char* pcPayload, uint16_t usPayloadLen){
		uint8_t result_data[MQTT_MAX_PACKET_SIZE];
		uint16_t result_data_len;

		/*
		ByzanceLogger::debug("*** pcTopicname = %s, usTopicLen = %d\n", pcTopicName, usTopicLen);
		ByzanceLogger::debug("*** pcPayload = %s, usPayloadLen = %d\n", pcPayload, usPayloadLen);
		*/

		// Prekonvertuji pro protokol.
		convert_mqtt_to_protocol(result_data, &result_data_len, pcTopicName, usTopicLen, pcPayload, usPayloadLen);

		// Necham to odeslat pres protokol.
		//Byzance::_pBus->send_data(result_data, result_data_len, SHORT_ID_YODA);
	}




	void Byzance::led_sys_thread() {
	#if ENABLE_LED_SYS1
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


#define PRTCLDBG_CB 1



	void Byzance::callback_rx_finished(void){
		BUSDBG_CB((const char*)"***** bus_callback_rx_finished - ALL RECEIVED /VF/.\n");

		/*BUSDBG_CB((const char*)"[Byzance::callback_rx_finished] data_len=%03dB, src short_id=%d ,src full_id=%s\n", _pBus->get_rx_data_len(), _pBus->get_src_short_id(), _pBus->get_dev_list()->get_full_id(_pBus->get_src_short_id()));

		BUSDBG_CB((const char*)"Vypis dat po bytech:\n");
		for(uint16_t i = 0; i < _pBus->get_rx_data_len(); i++){
			BUSDBG_CB((const char*)"%c,", _pBus->get_rx_data()[i]);
		}
		BUSDBG_CB((const char*)"%\n");

		// Zavolam si obsluhu MQTT a predam od device prijata data.
		Byzance::device_incomming_message(_pBus->get_dev_list()->get_full_id(_pBus->get_src_short_id()), _pBus->get_rx_data());

		// Smazu flag, tzn. data jsem si vyzvedl.
		_pBus->clear_rx_flag();*/
	}

	void Byzance::callback_tx_finished(void){
		BUSDBG_CB((const char*)"***** bus_callback_tx_finished - ALL SEND.\n");
	}

	void Byzance::callback_rx_long_data(void){
		BUSDBG_CB((const char*)"***** bus_callback_rx_long_data\n");
	}

	void Byzance::callback_rx_long_part(void){
		/*BUSDBG_CB((const char*)"***** bus_callback_rx_long_part - data available Callback = %03dB.\n", _pBus->get_rx_data_len());

		for(uint16_t i = 0; i < _pBus->get_rx_data_len(); i++){
			BUSDBG_CB((const char*)"%c,", _pBus->get_rx_data()[i]);
		}
		BUSDBG_CB((const char*)"%\n");

		// Smazu flag, tzn. data jsem si vyzvedl.
		_pBus->clear_rx_flag();*/
	}

	void Byzance::callback_overflow(void){
		BUSDBG_CB((const char*)"***** bus_callback_overflow\n");
	}


	void Byzance::callback_tx_failed(void){
		BUSDBG_CB((const char*)"***** bus_callback_tx_failed\n");
	}



	void Byzance::callback_connection_change(int16_t short_id){
		BUSDBG_CB((const char*)"***** callback_connection_change: Short ID = 0x%04X\n", short_id);
		Byzance::_sysLedSpeed = 1;	// Enumerace probehla, device ma nove Short ID.
	}

	void Byzance::callback_binary_transfered(void){
		BUSDBG_CB((const char*)"***** callback_binary_transfered\nDevice restart...\n\n");
		int32_t tmp = 1;

		// Zapisu flag pro update fw pro bootlader
		_int_mem->write_data(INTPART_CONFIG, INTMEM_OFFSET_NEW_FIRMWARE_SIZE, &tmp, INTMEM_SIZEOF_NEW_FIRMWARE_SIZE);

		for(uint8_t i = 0; i < 8; i++){
			ledRed.write(1); Thread::wait(20);
			ledRed.write(0); Thread::wait(100);
		}
		NVIC_SystemReset();
	}
#endif







