#include "ByzanceWorker.h"

#if defined(TARGET_BYZANCE_YODAG2)

ExtMem 					*ByzanceWorker::_ext_mem;
IntMem 					*ByzanceWorker::_int_mem;
EthernetInterface		*ByzanceWorker::_eth;
ESP8266					*ByzanceWorker::_wifi;


message_struct 			ByzanceWorker::msg_out;

string 					ByzanceWorker::subtopic;
string 					ByzanceWorker::outcomming_topic_name;
picojson::value 		ByzanceWorker::json_data_incomming;
picojson::object 		ByzanceWorker::json_object_outcomming;

bool 					ByzanceWorker::instanceFlag = false;
ByzanceWorker 			* ByzanceWorker::single = NULL;

ByzanceWorker * ByzanceWorker::init(ExtMem* extmem, IntMem* intmem, EthernetInterface* eth, ESP8266* wifi){
	if(!instanceFlag){
		single = new ByzanceWorker();
		instanceFlag = true;

		ByzanceWorker::_ext_mem = extmem;
		ByzanceWorker::_int_mem = intmem;
		ByzanceWorker::_eth		= eth;
		ByzanceWorker::_wifi 	= wifi;

		YodaG2Commands::init(extmem, intmem);
		YodaG2Settings::init(extmem);
		YodaG2Info::init(extmem, eth, wifi);
	}
	return single;
}

#elif defined (TARGET_BYZANCE_BUSKITG2) || defined (TARGET_BYZANCE_WRLSKITG2)

IntMem 					*ByzanceWorker::_intmem;
Sender 					*ByzanceWorker::_sender;
message_struct 			ByzanceWorker::msg_out;

string 					ByzanceWorker::subtopic;
string 					ByzanceWorker::outcomming_topic_name;
string 					ByzanceWorker::str;
picojson::value 		ByzanceWorker::json_data_incomming;
picojson::object 		ByzanceWorker::json_object_outcomming;

bool 					ByzanceWorker::instanceFlag = false;
ByzanceWorker 			* ByzanceWorker::single = NULL;

ByzanceWorker * ByzanceWorker::init(IntMem* intmem, Sender *sender){
	if(!instanceFlag){
		single = new ByzanceWorker();
		instanceFlag = true;

		ByzanceWorker::_intmem = intmem;
		ByzanceWorker::_sender = sender;

		DeviceG2Commands::init(intmem, sender);
		DeviceG2Settings::init(intmem, sender);
		DeviceG2Info::init(intmem, sender);
	}
	return single;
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
char ByzanceWorker::process(message_struct* msg_in){

	std::size_t pos;
	uint32_t rc;

	/************************************************************
	 *
	 *   VOLÁNÍ REGISTROVANÝCH CALLBACKŮ
	 *
	 ************************************************************/

	/************************************************************
	 *   DIGITAL_IN - vyvolá se interrupt v main
	 ************************************************************/
	constexpr uint32_t din_len = strlen("digital_in/");
	pos=msg_in->topic.find("digital_in/");
	if (pos!=std::string::npos){

		/*string digital_pin_name = msg_in->topic.substr(msg_in->topic.rfind("/") + 1);
		WORKER_DEBUG("name=%s\n", digital_pin_name.c_str());*/

		string digital_pin_name = msg_in->topic.substr(din_len, msg_in->topic.find("/", din_len) - din_len);
		WORKER_DEBUG("name =%s\n", digital_pin_name.c_str());


		char digital_pin_value = msg_in->payload.at(0);
		WORKER_DEBUG("firstPayloadChar=%c\n", digital_pin_value);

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
	constexpr uint32_t ain_len = strlen("analog_in/");
	pos=msg_in->topic.find("analog_in/");

	WORKER_DEBUG("pos=%d (%d)\n", pos, std::string::npos);
	if (pos!=std::string::npos){

		/*WORKER_DEBUG("topic.length=%d\n", (uint32_t)pos, (uint32_t)msg_in->topic.length());
		WORKER_DEBUG("rfind=%d\n", msg_in->topic.rfind("/"));
		WORKER_DEBUG("find=%d\n", msg_in->topic.find("/"));
		WORKER_DEBUG("strlen(\"analog_in/\")=%d\n", strlen("analog_in/"));*/

		/*string name = msg_in->topic.substr(ain_len, msg_in->topic.length() - ain_len);
		WORKER_DEBUG("name 1=%s\n", name.c_str());

		name = msg_in->topic.substr(msg_in->topic.rfind("/") + 1);
		WORKER_DEBUG("name 2=%s\n", name.c_str());


		name = msg_in->topic.substr(len, msg_in->topic.rfind("/") - ain_len);
		WORKER_DEBUG("name 3=%s\n", name.c_str());*/

		string name = msg_in->topic.substr(ain_len, msg_in->topic.find("/", ain_len) - ain_len);
		WORKER_DEBUG("name =%s\n", name.c_str());

		float val = atof(msg_in->payload.c_str());
		WORKER_DEBUG("val=%f\n", val);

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
	constexpr uint32_t min_len = strlen("message_in/");
	pos=msg_in->topic.find("message_in/");
	if (pos!=std::string::npos){
		//string name = msg_in->topic.substr(msg_in->topic.rfind("/") + 1);
		string name = msg_in->topic.substr(min_len, msg_in->topic.find("/", min_len) - min_len);

		WORKER_DEBUG("name=%s\n", name.c_str());

		for(unsigned int i=0; i<ByzanceCore::_messageInputs->size(); ++i) {
			if (strcmp((*ByzanceCore::_messageInputs)[i].get_name(), name.c_str()) == 0) {
				ByzanceParser* bp = new ByzanceParser((char*)msg_in->payload.data(), msg_in->payload.length());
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

	//string subtopic;
	//string outcomming_topic_name;

	// příchozí data jsou zatím neurčitého typu
	// proto zvaliduju, jestli je to JSON objekt
	//

	// odchozí data budou typu JSON objekt
	//picojson::object json_object_outcomming;

	// do odchozího topicu se zkopíruje příchozí
	// *_in/* se nahradí za *_out/*

	json_object_outcomming.clear();
	//picojson::value().clear();

	outcomming_topic_name = msg_in->topic;

	pos = outcomming_topic_name.find("_in/");
	if (pos != string::npos ) {
		outcomming_topic_name.replace(pos, 4, "_out/" );   // 4 = length("_in/)
	}

	// do odpovědi se vloží, že je to odpověď
	json_object_outcomming["type"] = picojson::value("response");

	rc = ByzanceJson::validate(msg_in, json_data_incomming);
	if(rc){
		WORKER_ERROR("worker: json invalid (error=0x%08X)\n", rc);
		json_object_outcomming["status"] = picojson::value("error");
		json_object_outcomming["error"] = picojson::value("invalid json");
		json_object_outcomming["error_code"] = picojson::value((double)rc);
		goto send_response;
	};

	WORKER_INFO("worker: json ok\n");

    // vložím od ochozího jsonu stejný messageId, jako je příchozí messageId
    json_object_outcomming["messageId"] = picojson::value(json_data_incomming.get("messageId").get<string>().c_str());

#if WORKER_DEBUGGING && (WORKER_DEBUGGING_LEVEL == DEBUG_LEVEL_TRACE)
	ByzanceJson::show(json_data_incomming);
#endif

	/************************************************************
	 *   COMMAND_IN - provede se command
	 ************************************************************/
	pos=msg_in->topic.find("command_in/");
	if (pos!=std::string::npos){

		// vyrobí se subtopic, do kterého se usekne z topicu command_in/
		subtopic = msg_in->topic.substr(pos + strlen("command_in/"));

		#if defined(TARGET_BYZANCE_YODAG2)
		rc = YodaG2Commands::process(json_data_incomming, json_object_outcomming, subtopic);
		#elif defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
		rc = DeviceG2Commands::process(json_data_incomming, json_object_outcomming, subtopic);
		#else
		#error "Unknown target in ByzanceWorker.cpp"
		#endif

		if(!rc){
			WORKER_INFO("worker: command processing done\n");
			json_object_outcomming["status"] = picojson::value("ok");
		} else{
			WORKER_ERROR("worker: command error=0x%08X\n", rc);
			json_object_outcomming["status"] = picojson::value("error");
			json_object_outcomming["error"] = picojson::value("something is wrong in command");
			json_object_outcomming["error_code"] = picojson::value((double)rc);
		}

		goto send_response;

	}

	/************************************************************
	 *   SETTINGS_IN - provede se settings
	 ************************************************************/
	pos=msg_in->topic.find("settings_in/");
	if (pos!=std::string::npos){

		// vyrobí se subtopic, do kterého se usekne z topicu command_in/
		subtopic = msg_in->topic.substr(pos + strlen("settings_in/"));

		#if defined(TARGET_BYZANCE_YODAG2)
		rc = YodaG2Settings::process(json_data_incomming, json_object_outcomming, subtopic);
		#elif defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
		rc = DeviceG2Settings::process(json_data_incomming, json_object_outcomming, subtopic);
		#else
		#error "Unknown target in ByzanceWorker.cpp"
		#endif

		if(!rc){
			WORKER_INFO("worker: settings processing done\n");
			json_object_outcomming["status"] = picojson::value("ok");
		} else {
			WORKER_ERROR("worker: settings error=0x%08X\n", rc);
			json_object_outcomming["status"] = picojson::value("error");
			json_object_outcomming["error"] = picojson::value("something is wrong in settings");
			json_object_outcomming["error_code"] = picojson::value((double)rc);
		}

		goto send_response;

	}

	/************************************************************
	 *   INFO_IN - provede se info
	 ************************************************************/
	pos=msg_in->topic.find("info_in/");
	if (pos!=std::string::npos){

		// vyrobí se subtopic, do kterého se usekne z topicu command_in/
		subtopic = msg_in->topic.substr(pos + strlen("info_in/"));

		#if defined(TARGET_BYZANCE_YODAG2)
		rc = YodaG2Info::process(json_data_incomming, json_object_outcomming, subtopic);
		#elif defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
		rc = DeviceG2Info::process(json_data_incomming, json_object_outcomming, subtopic);
		#else
		#error "Unknown target in ByzanceWorker.cpp"
		#endif

		if(!rc){
			WORKER_INFO("worker: info processing done\n");
			json_object_outcomming["status"] = picojson::value("ok");
		} else {
			WORKER_ERROR("worker: info error=0x%08X\n", rc);
			json_object_outcomming["status"] = picojson::value("error");
			json_object_outcomming["error"] = picojson::value("something is wrong in info");
			json_object_outcomming["error_code"] = picojson::value((double)rc);
		}

		goto send_response;
	}

	send_response:

	#if WORKER_DEBUGGING && (WORKER_DEBUGGING_LEVEL == DEBUG_LEVEL_TRACE)
		ByzanceJson::show(json_object_outcomming);
	#endif

	//json_object_outcomming.
	//Byzance::print_stack();
	//json_object_outcomming.clear();
	//WORKER_DEBUG("STR 1: capacity=%d, size=%d\n", str.capacity(), str.size());
	//WORKER_DEBUG("JSON: capacity=%d, size=%d\n", picojson::value(json_object_outcomming).serialize().capacity(), picojson::value(json_object_outcomming).serialize().size());

	// tu je problem:
	//str.clear();
	//WORKER_DEBUG("After clear..\n");
	//str.reserve(250);
	//WORKER_DEBUG("After reserve..\n");
	//WORKER_DEBUG("After size.. %d\n", json_object_outcomming.size());


	//picojson::value(json_object_outcomming).serialize(false);
	//WORKER_DEBUG("After serialize..\n");


	msg_out.payload.assign(picojson::value(json_object_outcomming).serialize(false));
	//WORKER_DEBUG("STR 2: capacity=%d, size=%d\n", str.capacity(), str.size());


	//WORKER_DEBUG("worker: response len = %d ", str.length());
	//WORKER_DEBUG("(%s)\n", str.c_str());

	/*****************************************************
	 *
	 *     ODESLÁNÍ ODPOVĚDI
	 *
	 *****************************************************/
	if(!msg_out.payload.empty()){
		msg_out.topic = outcomming_topic_name;
		//msg_out.payload = str;

		#if defined(TARGET_BYZANCE_YODAG2)
		ByzanceClient::send_message(DEVTYPE_YODA, &msg_out);
		#elif defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
		// pridan navazani na sender
		//WORKER_ERROR("// pridan navazani na sender\n");
		ByzanceCore::_sender->send_msg(&msg_out);
		#endif

	} else {
		WORKER_ERROR("worker: response serialize error\n");
	}

	return 1;
}
