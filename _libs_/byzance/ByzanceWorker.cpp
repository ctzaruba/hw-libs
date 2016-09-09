#include "mbed.h"
#include "ByzanceWorker.h"
#include "ExtMem.h"
#include "extmem_config.h"

#include "ByzanceLogger.h"

#include "support_functions.h"
#include "MqttBuffer.h"
#include "ByzanceJson.h"

#include "ByzanceCore.h"
#include "ByzanceClient.h"

#if defined(TARGET_BYZANCE_YODAG2)
	#include "YodaG2Commands.h"
	#include "YodaG2Settings.h"
	#include "YodaG2Info.h"

	ExtMem *ByzanceWorker::_extmem;

	void ByzanceWorker::init(ExtMem* extmem){
		ByzanceWorker::_extmem = extmem;
	}

#elif defined (TARGET_BYZANCE_BUSKITG2)
	#include "DeviceG2Commands.h"
	#include "DeviceG2Settings.h"
	#include "DeviceG2Info.h"

	IntMem *ByzanceWorker::_intmem;
	Sender *ByzanceWorker::_sender;

	void ByzanceWorker::init(IntMem* intmem, Sender *sender){
		ByzanceWorker::_intmem = intmem;
		ByzanceWorker::_sender = sender;
	}

#elif defined (TARGET_BYZANCE_WRLSKITG2)
	#include "DeviceG2Commands.h"
	#include "DeviceG2Settings.h"
	#include "DeviceG2Info.h"

	IntMem *ByzanceWorker::_intmem;
	Sender *ByzanceWorker::_sender;

	void ByzanceWorker::init(IntMem* intmem, Sender *sender){
		ByzanceWorker::_intmem = intmem;
		ByzanceWorker::_sender = sender;
	}

#else
	#error "Unknown target in ByzanceWorker.cpp"
#endif


/*
 * ByzanceWorker třídí příchozí zprávy a zpracovává je,
 * podle toho, co v těch zprávách je a do jakých topiců patří
 *
 * return 0 - vše OK
 * return číslo - chyba
 * todo: dopsat lepší dokumentaci :)
 */
char ByzanceWorker::process(message_struct msg_in){

	std::size_t pos;
	char rc;

	/************************************************************
	 *
	 *   VOLÁNÍ REGISTROVANÝCH CALLBACKŮ
	 *
	 ************************************************************/

	/************************************************************
	 *   DIGITAL_IN - vyvolá se interrupt v main
	 ************************************************************/
	pos=msg_in.topic.find("digital_in/");
	if (pos!=std::string::npos){

		string digital_pin_name = msg_in.topic.substr(msg_in.topic.rfind("/") + 1);

		ByzanceLogger::debug("name=%s\n", digital_pin_name.c_str());

		char digital_pin_value = msg_in.payload.at(0);
		ByzanceLogger::debug("firstPayloadChar=%c\n", digital_pin_value);

		bool val = !(digital_pin_value == '0' || digital_pin_value == 'f' || digital_pin_value == 'F');

		for(unsigned int i=0; i<ByzanceCore::_digitalInputs->size(); ++i) {
			if (strcmp((*ByzanceCore::_digitalInputs)[i].get_name(), digital_pin_name.c_str()) == 0) {
				(*ByzanceCore::_digitalInputs)[i].call(val);
			}
		}

		return 0;
	}

	/************************************************************
	 *   ANALOG_IN - vyvolá se interrupt v main
	 ************************************************************/
	pos=msg_in.topic.find("analog_in/");
	if (pos!=std::string::npos){
		string name = msg_in.topic.substr(msg_in.topic.rfind("/") + 1);

		ByzanceLogger::debug("name=%s\n", name.c_str());

		float val = atof(msg_in.payload.c_str());
		ByzanceLogger::debug("val=%f\n", val);

		for(unsigned int i=0; i<ByzanceCore::_analogInputs->size(); ++i) {
			if (strcmp((*ByzanceCore::_analogInputs)[i].getName(), name.c_str()) == 0) {
				(*ByzanceCore::_analogInputs)[i].call(val);
			}
		}

		return 0;
	}

	/************************************************************
	 *   MESSAGE_IN - vyvolá se interrupt v main
	 ************************************************************/
	pos=msg_in.topic.find("message_in/");
	if (pos!=std::string::npos){
		string name = msg_in.topic.substr(msg_in.topic.rfind("/") + 1);

		ByzanceLogger::debug("name=%s\n", name.c_str());

		for(unsigned int i=0; i<ByzanceCore::_messageInputs->size(); ++i) {
			if (strcmp((*ByzanceCore::_messageInputs)[i].get_name(), name.c_str()) == 0) {
				ByzanceParser* bp = new ByzanceParser((char*)msg_in.payload.data(), msg_in.payload.length());
				(*ByzanceCore::_messageInputs)[i].call(bp);
				delete bp;
			}
		}

		return 0;
	}

	/************************************************************
	 *
	 *   NÁSLEDUJÍCÍ ZPRÁVY MAJÍ V SOBĚ JSON
	 *
	 ************************************************************/

	string subtopic;
	string outcomming_topic_name;

	// příchozí data jsou zatím neurčitého typu
	// proto zvaliduju, jestli je to JSON objekt
	picojson::value json_data_incomming;

	// odchozí data budou typu JSON objekt
	picojson::object json_object_outcomming;

	/************************************************************
	 *   COMMAND_IN - provede se command
	 ************************************************************/
	pos=msg_in.topic.find("command_in/");
	if (pos!=std::string::npos){

		// vyrobí se subtopic, do kterého se usekne z topicu command_in/
		subtopic = msg_in.topic.substr(pos + strlen("command_in/"));

		json_object_outcomming["type"] = picojson::value("response");

		rc = ByzanceJson::validate(&msg_in, json_data_incomming);
		if(rc){
			ByzanceLogger::error("worker: json invalid (error=%d)\n", rc);
			json_object_outcomming["status"] = picojson::value("error");
			json_object_outcomming["error"] = picojson::value("invalid json");
		} else {
			ByzanceLogger::error("worker: json ok\n");

            // vložím od ochozího jsonu stejný messageId, jako je příchozí messageId
            json_object_outcomming["messageId"] = picojson::value(json_data_incomming.get("messageId").get<string>().c_str());

			#if ENABLE_JSON_CONSOLE
			ByzanceJson::show(json_data_incomming);
			#endif

			#if defined(TARGET_BYZANCE_YODAG2)
			rc = YodaG2Commands::process(json_data_incomming, json_object_outcomming, subtopic, ByzanceWorker::_extmem);
			#elif defined(TARGET_BYZANCE_WRLSKITG2)
			rc = DeviceG2Commands::process(json_data_incomming, json_object_outcomming, subtopic, ByzanceWorker::_intmem);
			#elif defined(TARGET_BYZANCE_BUSKITG2)
			rc = DeviceG2Commands::process(json_data_incomming, json_object_outcomming, subtopic, ByzanceWorker::_intmem);
			#else
			#error "Unknown target in ByzanceWorker.cpp\n"
			#endif

			if(!rc){
				ByzanceLogger::error("worker: command ok\n");
				outcomming_topic_name+="command_out/";
				outcomming_topic_name+=subtopic;
				json_object_outcomming["status"] = picojson::value("ok");
			} else {
				ByzanceLogger::error("worker: command error (code=%d)\n", rc);
				json_object_outcomming["status"] = picojson::value("error");
				json_object_outcomming["error"] = picojson::value("something is wrong in settings");
			}
		}
	}

	/************************************************************
	 *   SETTINGS_IN - provede se settings
	 ************************************************************/
	pos=msg_in.topic.find("settings_in/");
	if (pos!=std::string::npos){

		// vyrobí se subtopic, do kterého se usekne z topicu command_in/
		subtopic = msg_in.topic.substr(pos + strlen("settings_in/"));

		json_object_outcomming["type"] = picojson::value("response");

		rc = ByzanceJson::validate(&msg_in, json_data_incomming);
		if(rc){
			ByzanceLogger::error("worker: json invalid (error=%d)\n", rc);
			json_object_outcomming["status"] = picojson::value("error");
			json_object_outcomming["error"] = picojson::value("invalid json");
		} else {
			ByzanceLogger::error("worker: json ok\n");

			// vložím od ochozího jsonu stejný messageId, jako je příchozí messageId
			json_object_outcomming["messageId"] = picojson::value(json_data_incomming.get("messageId").get<string>().c_str());

			#if ENABLE_JSON_CONSOLE
			ByzanceJson::show(json_data_incomming);
			#endif

			#if defined(TARGET_BYZANCE_YODAG2)
			rc = YodaG2Settings::process(json_data_incomming, json_object_outcomming, subtopic, ByzanceWorker::_extmem);
			#elif defined(TARGET_BYZANCE_WRLSKITG2)
			rc = DeviceG2Settings::process(json_data_incomming, json_object_outcomming, subtopic, ByzanceWorker::_intmem);
			#elif defined(TARGET_BYZANCE_BUSKITG2)
			rc = DeviceG2Settings::process(json_data_incomming, json_object_outcomming, subtopic, ByzanceWorker::_intmem);
			#else
			#error "Unknown target in ByzanceWorker.cpp\n"
			#endif

			if(!rc){
				ByzanceLogger::error("worker: settings ok\n");
				outcomming_topic_name+="settings_out/";
				outcomming_topic_name+=subtopic;
				json_object_outcomming["status"] = picojson::value("ok");
			} else {
				ByzanceLogger::error("worker: settings error (code=%d)\n", rc);
				json_object_outcomming["status"] = picojson::value("error");
				json_object_outcomming["error"] = picojson::value("something is wrong in command");
			}
		}
	}

	/************************************************************
	 *   INFO_IN - provede se info
	 ************************************************************/
	pos=msg_in.topic.find("info_in/");
	if (pos!=std::string::npos){

		// vyrobí se subtopic, do kterého se usekne z topicu command_in/
		subtopic = msg_in.topic.substr(pos + strlen("info_in/"));

		json_object_outcomming["type"] = picojson::value("response");

		rc = ByzanceJson::validate(&msg_in, json_data_incomming);
		if(rc){
			ByzanceLogger::error("worker: json invalid (error=%d)\n", rc);
			json_object_outcomming["status"] = picojson::value("error");
			json_object_outcomming["error"] = picojson::value("invalid json");
		} else {
			ByzanceLogger::error("worker: json ok\n");

            // vložím od ochozího jsonu stejný messageId, jako je příchozí messageId
            json_object_outcomming["messageId"] = picojson::value(json_data_incomming.get("messageId").get<string>().c_str());

			#if ENABLE_JSON_CONSOLE
			ByzanceJson::show(json_data_incomming);
			#endif

			#if defined(TARGET_BYZANCE_YODAG2)
			rc = YodaG2Info::process(json_data_incomming, json_object_outcomming, subtopic, ByzanceWorker::_extmem);
			#elif defined(TARGET_BYZANCE_WRLSKITG2)
			rc = DeviceG2Info::process(json_data_incomming, json_object_outcomming, subtopic, ByzanceWorker::_intmem);
			#elif defined(TARGET_BYZANCE_BUSKITG2)
			rc = DeviceG2Info::process(json_data_incomming, json_object_outcomming, subtopic, ByzanceWorker::_intmem);
			#else
			#error "Unknown target in ByzanceWorker.cpp\n"
			#endif

			if(!rc){
				ByzanceLogger::error("worker: info ok\n");
				outcomming_topic_name+="command_out/";
				outcomming_topic_name+=subtopic;
				json_object_outcomming["status"] = picojson::value("ok");
			} else {
				ByzanceLogger::error("worker: info error (code=%d)\n", rc);
				json_object_outcomming["status"] = picojson::value("error");
				json_object_outcomming["error"] = picojson::value("something is wrong in info");
			}
		}
	}

	#if ENABLE_JSON_CONSOLE
	ByzanceJson::show(json_object_outcomming);
	#endif

	string str = picojson::value(json_object_outcomming).serialize();
	ByzanceLogger::debug("worker: response len = %d\n", str.length());

	/*****************************************************
	 *
	 *     ODESLÁNÍ ODPOVĚDI
	 *
	 *****************************************************/
	if(!str.empty()){
		message_struct msg_out;
		msg_out.topic = outcomming_topic_name;
		msg_out.payload = str;

		#if defined(TARGET_BYZANCE_YODAG2)
		ByzanceClient::send_yoda_message(msg_out);
		#elif defined(TARGET_BYZANCE_WRLSKITG2)
		Byzance::_sender->send_msg(&msg_out);
		#elif defined(TARGET_BYZANCE_BUSKITG2)
		Byzance::_sender->send_msg(&msg_out);
		#endif

	} else {
		ByzanceLogger::error("worker: response serialize error\n");
	}



	return 1;
}
