#if defined(TARGET_BYZANCE_YODAG2)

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

#include "YodaG2Commands.h"

ExtMem *ByzanceWorker::_extmem;

void ByzanceWorker::init(ExtMem* extmem){
	ByzanceWorker::_extmem = extmem;
}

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

			YodaG2Commands::process(json_data_incomming, json_object_outcomming, subtopic, ByzanceWorker::_extmem);
			if(!rc){
				ByzanceLogger::error("worker: command ok\n");
				outcomming_topic_name+="command_out/";
				outcomming_topic_name+=subtopic;
				json_object_outcomming["status"] = picojson::value("ok");
			} else {
				ByzanceLogger::error("worker: command error (code=%d)\n", rc);
				json_object_outcomming["status"] = picojson::value("error");
				json_object_outcomming["error"] = picojson::value("command error");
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
	 *     ODESLÁNÍ DO BROKERU
	 *
	 *****************************************************/
	if(!str.empty()){
		message_struct msg_out;
		msg_out.topic = outcomming_topic_name;
		msg_out.payload = str;
		ByzanceClient::send_yoda_message(msg_out);
	} else {
		ByzanceLogger::error("worker: response serialize error\n");
	}



	return 1;
}

#endif

#ifdef ZATIM_SE_NEPOUZIJE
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
		rc = ByzanceWorker::json_validate(msg, json_data_incomming);

		if(rc){
			ByzanceLogger::error("INVALID JSON (error=%d)\n", rc);
		} else {
			ByzanceLogger::error("JSON OK\n");

			#if ENABLE_JSON_CONSOLE
			ByzanceWorker::json_show(json_data_incomming);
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
		ByzanceWorker::json_show(json_object_outcomming);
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
			ByzanceClient::send_yoda_message(msg_out);
		} else {
			ByzanceLogger::error("ERROR: Serialized string is empty!!!\n");
		}

}


#endif







