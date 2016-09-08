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

#include "YodaG2HttpServer.h"

#include "MqttBuffer.h"

#include "ByzanceClient.h"

#include "ByzanceWorker.h"


Thread                                                                                      *Byzance::_thread_byzance;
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

	Byzance::_thread_byzance = new Thread(osPriorityNormal, 4096);
	Byzance::_thread_byzance->start(&Byzance::thread_byzance);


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

	ByzanceWorker::init(Byzance::_extmem);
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

/*
 * Byzance knihovna se připojí k Brokeru a pustí HTTP server
 */
Byzance_Err_TypeDef Byzance::connect() {

	// uvnitř už se pustí svoje vlákno
	ByzanceClient::run();

	//YodaG2HttpServer::run();

    return BYZANCE_OK;
}

/*
 * Byzance knihovna se odpojí od Brokeru a zastaví HTTP server
 */
Byzance_Err_TypeDef Byzance::disconnect() {

	ByzanceClient::stop();

	//YodaG2HttpServer::stop();

    return BYZANCE_OK;
}


/*
void Byzance::attach_new_device(void (*function)(char *)) {
	//Byzance::_pBus->AttachNewDevFound(function);
	ByzanceLogger::debug("[Byzance::attach_new_device] \n", );
}
*/

void Byzance::thread_byzance() {

	Byzance::_ledSys->period(0.005f);

	Byzance::_sysLedSpeed = 5;

	char rc;

	while(true) {

		if(ByzanceClient::is_connected()){
			Byzance::_sysLedSpeed = 1;

			message_struct msg_in;

			rc = ByzanceClient::get_yoda_message(&msg_in);
			if(!rc){
				/*
				 * Tady se zpracovává zpráva určená Yodovi
				 * prefix topic yoda_XXX/ je useknuty
				 */
				ByzanceWorker::process(msg_in);

			}

			rc = ByzanceClient::get_device_message(&msg_in);
			if(!rc){
				/*
				 * tady se zpráva předá Viktorovému protokolu
				 * prefix topic yoda_XXX/device_in/XXXX je useknuty
				 * asi by se tu mohla i zabalit do protokolu
				 */

				// tady by melo byt volani protokolu
			}

		} else {
			Byzance::_sysLedSpeed = 5;
		}

		/*
		 * TODO: tady asi poběží dotazování Viktorového protokolu, jestli má něco k odeslání do Brokeru
		 */

		/*
		 * SYSTEM LED
		 */
		for(float p = 0.0f; p < 1.0f; p += 0.05f) {
			*Byzance::_ledSys = p;
			Thread::wait(Byzance::_sysLedSpeed*10);
		}
		for(float p = 1.0f; p > 0.0f; p -= 0.05f) {
			*Byzance::_ledSys = p;
			Thread::wait(Byzance::_sysLedSpeed*10);
		}
	}


}

/**
 * State machine cele komunikace.
 * Vlakno je volano podle volby cekaci doby Thread::wait(50);, po vetsinu casu vlakno spi.
 * https://developer.mbed.org/questions/4632/Keeping-a-thread-object-alive-without-sp/
 */
void Byzance::protocol_thread(){
	Byzance::_pBus->run();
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
	ByzanceClient::send_device_message(msg);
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

	ByzanceClient::send_yoda_message(msg);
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
