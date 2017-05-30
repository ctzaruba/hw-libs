#include "ByzanceWorker.h"

IntMem 					*ByzanceWorker::_intmem;

// outcomming data
string 					ByzanceWorker::_outcomming_topic;
picojson::object		ByzanceWorker::_outcomming_json;

string 					ByzanceWorker::_slow_topic;
string 					ByzanceWorker::_slow_msgid;

#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
ExtMem 					*ByzanceWorker::_extmem;
EthernetInterface		*ByzanceWorker::_eth;

#if defined(TARGET_BYZANCE_YODAG2)
ESP8266					*ByzanceWorker::_wifi;
#endif

struct_config_yoda*		ByzanceWorker::_config;
#elif	defined (TARGET_BYZANCE_BUSKITG2) || \
		defined (TARGET_BYZANCE_WRLSKITG2)
struct_config_device*	ByzanceWorker::_config;
Sender 					*ByzanceWorker::_sender;
#endif

bool 					ByzanceWorker::instanceFlag = false;
ByzanceWorker 			* ByzanceWorker::single = NULL;

Callback<void(WorkerState_t)> ByzanceWorker::_worker_state_changed;

#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
ByzanceWorker * ByzanceWorker::init(ExtMem* extmem, IntMem* intmem, struct_config_yoda* config){
	if(!instanceFlag){
		single = new ByzanceWorker();
		instanceFlag = true;

		_extmem = extmem;
		_intmem = intmem;

		_config = config;

		YODACommands::init(&_outcomming_json, _config, extmem, intmem);
		YODACommands::init_slow(&_slow_topic, &_slow_msgid);
		YODACommands::attach_state_changed(&_callback_commands_state_changed);
		YODACommands::attach_done(&_request_done);

		YODASettings::init(&_outcomming_json, _config, extmem);
		YODASettings::attach_done(&_request_done);

		YODAInfo::init(&_outcomming_json, _config, extmem);
		YODAInfo::attach_done(&_request_done);

	}
	return single;
}

void ByzanceWorker::init_eth(EthernetInterface* eth){
	_eth	= eth;
	YODAInfo::init_eth(_eth);
}
#endif

#if defined(TARGET_BYZANCE_YODAG2)
void ByzanceWorker::init_wifi(ESP8266* wifi){
	_wifi 	= wifi;
	YODAInfo::init_wifi(_wifi);
}
#endif

#if	defined (TARGET_BYZANCE_BUSKITG2) || \
	defined (TARGET_BYZANCE_WRLSKITG2)

ByzanceWorker * ByzanceWorker::init(IntMem* intmem, Sender *sender){
	if(!instanceFlag){
		single = new ByzanceWorker();
		instanceFlag = true;

		ByzanceWorker::_intmem = intmem;
		ByzanceWorker::_sender = sender;

		DeviceG2Commands::init(&_outcomming_json, _config, intmem, sender);
		DeviceG2Settings::init(&_outcomming_json, _config, intmem, sender);
		DeviceG2Info::init(&_outcomming_json, _config, intmem, sender);
	}
	return single;
}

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

	uint32_t rc;

	static string subtopic;
	static picojson::value 	json_data_incomming;

	// do odchozího topicu se zkopíruje příchozí
	// *_in/* se nahradí za *_out/*

	_outcomming_json.clear();

	/*
	 * VALIDATION OF JSON AND MSGID
	 * IF INVALID, SEND ERROR TO HOMER
	 */
	rc = ByzanceJson::validate(msg_in, json_data_incomming);
	if(rc){

		// nahradím _in/ za _out/
		_create_outcomming_topic(msg_in->topic, _outcomming_topic);

		// do odpovědi se vloží, že je to odpověď
		_outcomming_json["type"] = picojson::value("response");

	    // vložím od ochozího jsonu stejný messageId, jako je příchozí messageId
	    _outcomming_json["messageId"] = picojson::value(json_data_incomming.get("messageId").get<string>().c_str());

		// nahlásí zrovna chybu
		send_response(rc, &_outcomming_json, &_outcomming_topic);
		return 1;
	};

	WORKER_INFO("worker: json ok\n");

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

		#if defined(TARGET_BYZANCE_YODAG2) || \
			defined(TARGET_BYZANCE_YODAG3E)
		YODACommands::process(json_data_incomming, subtopic);
		#elif	defined(TARGET_BYZANCE_BUSKITG2) || \
				defined(TARGET_BYZANCE_WRLSKITG2)
		DeviceG2Commands::process(json_data_incomming, subtopic);
		#else
		#error "Unknown target in ByzanceWorker.cpp"
		#endif

	}

	/************************************************************
	 *   SETTINGS_IN - provede se settings
	 ************************************************************/
	pos=msg_in->topic.find("settings_in/");
	if (pos!=std::string::npos){

		// vyrobí se subtopic, do kterého se usekne z topicu command_in/
		subtopic = msg_in->topic.substr(pos + strlen("settings_in/"));

		#if defined(TARGET_BYZANCE_YODAG2) || \
			defined(TARGET_BYZANCE_YODAG3E)
		YODASettings::process(json_data_incomming, subtopic);
		#elif	defined(TARGET_BYZANCE_BUSKITG2) || \
				defined(TARGET_BYZANCE_WRLSKITG2)
		DeviceG2Settings::process(json_data_incomming, subtopic);
		#else
		#error "Unknown target in ByzanceWorker.cpp"
		#endif

	}

	/************************************************************
	 *   INFO_IN - provede se info
	 ************************************************************/
	pos=msg_in->topic.find("info_in/");
	if (pos!=std::string::npos){

		// vyrobí se subtopic, do kterého se usekne z topicu command_in/
		subtopic = msg_in->topic.substr(pos + strlen("info_in/"));

		#if defined(TARGET_BYZANCE_YODAG2) || \
			defined(TARGET_BYZANCE_YODAG3E)
		YODAInfo::process(json_data_incomming, subtopic);
		#elif	defined(TARGET_BYZANCE_BUSKITG2) || \
				defined(TARGET_BYZANCE_WRLSKITG2)
		DeviceG2Info::process(json_data_incomming, subtopic);
		#else
		#error "Unknown target in ByzanceWorker.cpp"
		#endif


	}

	return 1;
}

void ByzanceWorker::yield(void){
	#if defined(TARGET_BYZANCE_YODAG2) || \
		defined(TARGET_BYZANCE_YODAG3E)
		YODACommands::yield();
	#endif
}

uint32_t ByzanceWorker::send_response(uint32_t rc, picojson::object* json, string* topic){

	static message_struct msg_out;

	/*
	 * CREATE RESPONSE JSON
	 */

	(*json)["type"] = picojson::value("response");

	if(!rc){
		(*json)["status"] = picojson::value("ok");
	} else{
		WORKER_ERROR("worker: command error=0x%d\n", rc);
		(*json)["status"] = picojson::value("error");

		// todo: vložit název chybového kódu
		(*json)["error"] = picojson::value("request went wrong");
		(*json)["error_code"] = picojson::value((double)rc);
	}

	#if WORKER_DEBUGGING && (WORKER_DEBUGGING_LEVEL == DEBUG_LEVEL_TRACE)
		ByzanceJson::show(*json);
	#endif

	/*
	 * SERIALIZE RESPONSE
	 */
	msg_out.payload.assign(picojson::value(*json).serialize(false));

	/*
	 * SEND RESPONSE
	 */
	if(!msg_out.payload.empty()){
		msg_out.topic = *topic;

		WORKER_INFO("worker: topic_out=%s\n", msg_out.topic.c_str());

		#if defined(TARGET_BYZANCE_YODAG2) || \
			defined(TARGET_BYZANCE_YODAG3E)
		ByzanceClient::send_message(DEVTYPE_YODA, &msg_out);
		#elif	defined(TARGET_BYZANCE_WRLSKITG2) || \
				defined(TARGET_BYZANCE_BUSKITG2)
		ByzanceCore::_sender->send_msg(&msg_out);
		#endif

	} else {
		WORKER_ERROR("worker: response serialize error\n");
	}

	return 0;
}

/*
 * @return true		- proběhlo to OK
 * @return false	- neproběhlo to OK
 */
bool ByzanceWorker::_create_outcomming_topic(string& in, string& out){

	std::size_t pos;

	out.assign(in);

	pos = out.find("_in/");
	if (pos != string::npos ) {
		out.replace(pos, 4, "_out/" );   // 4 = length("_in/)
		return true;
	}

	return false;

}

void ByzanceWorker::_request_done(worker_result* result){

	// tady by se měl zkopírovat příchozí do odchozího msgid
	// a in topic do out topicu

	ByzanceWorker::send_response(result->rc, result->json_out, result->topic);
}

void ByzanceWorker::attach_state_changed(void (*function)(WorkerState_t)) {
	TOPIC_COMMANDS_TRACE("worker: attaching worker state changed interrupt\n");
	_worker_state_changed = function;
}

void ByzanceWorker::_callback_info_state_changed(InfoState_t state){
	if(_worker_state_changed){
		TOPIC_COMMANDS_TRACE("worker: calling state changed callback\n");

		// tu se state přetypuje z INFO na WORKER state
		switch(state){
		case INFO_STATE_NONE:
			_worker_state_changed.call(WORKER_STATE_NONE);
			break;
		}

	}
}

void ByzanceWorker::_callback_settings_state_changed(SettingsState_t state){
	if(_worker_state_changed){
		TOPIC_COMMANDS_TRACE("worker: calling state changed callback\n");

		// tu se state přetypuje z SETTINGS na WORKER state
		switch(state){
		case SETTINGS_STATE_NONE:
			_worker_state_changed.call(WORKER_STATE_NONE);
			break;
		}

	}
}

void ByzanceWorker::_callback_commands_state_changed(CommandsState_t state){
	if(_worker_state_changed){
		TOPIC_COMMANDS_TRACE("worker: calling state changed callback\n");

		// tu se state přetypuje z COMMANDS na WORKER state
		_worker_state_changed.call(WORKER_STATE_NONE);
		switch(state){
		case COMMANDS_STATE_NONE:
			_worker_state_changed.call(WORKER_STATE_NONE);
			break;
		case COMMANDS_STATE_ERASE:
			_worker_state_changed.call(WORKER_STATE_COMMANDS_ERASE);
			break;
		case COMMANDS_STATE_UPLOAD:
			_worker_state_changed.call(WORKER_STATE_COMMANDS_UPLOAD);
			break;
		}
	}
}
